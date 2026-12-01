// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SomniCoreNPC.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USomniSteeringComponent;
class ASomniGoalAltar;
class ASomniHunterAI;

/** Estado emocional del Núcleo según la distancia a la amenaza. */
UENUM(BlueprintType)
enum class ESomniCoreState : uint8
{
	Tranquilo	UMETA(DisplayName="Tranquilo"),
	Alerta		UMETA(DisplayName="Alerta"),
	Panico		UMETA(DisplayName="Pánico")
};

/**
 * El NÚCLEO: cristal emisivo (Nexus) que huye del jugador (o del Cazador) hacia el altar de recomposición.
 * El color del material (parámetro ColorParameterName) y de la luz indica su estado.
 * Movimiento 100 % steering (USomniSteeringComponent), sin NavMesh, Behavior Trees ni StateTree.
 *
 *  - Tranquilo: Arrive + Wander
 *  - Alerta:    Arrive + Evade suave
 *  - Pánico:    Evade fuerte + Arrive bajo
 * El peso de Evade escala de forma continua con la cercanía. ObstacleAvoidance siempre activo.
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniCoreNPC : public ACharacter
{
	GENERATED_BODY()

public:
	ASomniCoreNPC();

	// ------------------------------------------------------------------ Componentes

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> CoreMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UPointLightComponent> CoreLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<USomniSteeringComponent> Steering;

	// ------------------------------------------------------------------ Percepción y estados

	/** Fuera de este radio la amenaza se ignora (Tranquilo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Percepcion", meta=(ClampMin="0"))
	float PerceptionRadius = 1200.f;

	/** Dentro de este radio el Núcleo entra en Pánico. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Percepcion", meta=(ClampMin="0"))
	float PanicRadius = 500.f;

	/** Margen para salir de un estado (evita parpadeos en el borde de los radios). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Percepcion", meta=(ClampMin="0"))
	float StateHysteresis = 60.f;

	/** Tranquilo: peso de Arrive. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0"))
	float ArriveWeightTranquilo = 1.f;

	/** Tranquilo: peso de Wander. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0"))
	float WanderWeightTranquilo = 0.35f;

	/** Alerta: peso de Arrive. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0"))
	float ArriveWeightAlerta = 1.f;

	/** Pánico: peso de Arrive (bajo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0"))
	float ArriveWeightPanico = 0.3f;

	/** Peso de Evade con la amenaza pegada. Peso = EvadeWeightMax * cercanía^EvadeCurveExponent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0"))
	float EvadeWeightMax = 3.5f;

	/** >1: Evade suave en Alerta y fuerte en Pánico (cercanía = 1 - distancia / PerceptionRadius). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0.1"))
	float EvadeCurveExponent = 2.f;

	/** Peso de Wander mientras huye (Alerta/Pánico). 0 = huida limpia; >0 = zigzag. Lo ajusta el escenario. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Estados", meta=(ClampMin="0"))
	float FleeWanderWeight = 0.f;

	// ------------------------------------------------------------------ Ruta

	/** Distancia a la que se da por alcanzado el punto de paso de la ruta (después va directo al altar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Objetivos", meta=(ClampMin="0"))
	float WaypointReachRadius = 300.f;

	/** Si en estos segundos no alcanza el punto de paso (p. ej. lo ha bloqueado la huida), lo abandona. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Objetivos", meta=(ClampMin="0"))
	float WaypointTimeout = 8.f;

	// ------------------------------------------------------------------ Reglas

	/** Si el jugador está a menos de esta distancia y pulsa F, absorbe al Núcleo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Absorcion", meta=(ClampMin="0"))
	float AbsorbRadius = 250.f;

	/** Altar destino. Si está vacío se busca el primero del nivel. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Steering|Objetivos")
	TObjectPtr<ASomniGoalAltar> GoalAltar;

	// ------------------------------------------------------------------ Visual

	/** Material opcional (debe tener un parámetro vectorial ColorParameterName). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	TObjectPtr<UMaterialInterface> CoreMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FName ColorParameterName = TEXT("Color");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FLinearColor ColorTranquilo = FLinearColor(0.10f, 0.75f, 1.00f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FLinearColor ColorAlerta = FLinearColor(1.00f, 0.55f, 0.05f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FLinearColor ColorPanico = FLinearColor(1.00f, 0.05f, 0.08f);

	/** Velocidad de transición de color entre estados. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual", meta=(ClampMin="0"))
	float ColorBlendSpeed = 6.f;

	/** Flotación de la esfera (solo visual). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual", meta=(ClampMin="0"))
	float BobAmplitude = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual", meta=(ClampMin="0"))
	float BobSpeed = 2.5f;

	/** Giro de la malla sobre su eje vertical (grados/s, solo visual). Se acelera con el estado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	float SpinSpeed = 40.f;

	/** Multiplicador del giro en Pánico (en Alerta se usa la mitad del extra). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual", meta=(ClampMin="0"))
	float PanicSpinMultiplier = 4.f;

	// ------------------------------------------------------------------ API

	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	ESomniCoreState GetCoreState() const { return CurrentState; }

	/** Nombre legible del estado (Tranquilo / Alerta / Pánico). */
	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	FString GetCoreStateName() const;

	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	AActor* GetCurrentThreat() const { return CurrentThreat.Get(); }

	/** Distancia (XY) a la amenaza actual; muy grande si no hay amenaza. */
	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	float GetThreatDistance() const { return ThreatDistance; }

	/** Peso de Evade aplicado en el último frame. */
	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	float GetCurrentEvadeWeight() const { return CurrentEvadeWeight; }

	/** Intenta ser absorbido por un pawn: true si está dentro de AbsorbRadius. */
	UFUNCTION(BlueprintCallable, Category="Somni|Nucleo")
	bool TryAbsorb(APawn* Absorber);

	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	bool CanBeAbsorbedBy(const APawn* Absorber) const;

	/** Vuelve al punto de inicio de la ronda. */
	UFUNCTION(BlueprintCallable, Category="Somni|Nucleo")
	void ResetToHome();

	/** Punto de inicio original (el colocado en el nivel). */
	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	FVector GetHomeLocation() const { return HomeTransform.GetLocation(); }

	/** Coloca al Núcleo en otro punto de inicio para esta ronda (sin cambiar su Home). */
	UFUNCTION(BlueprintCallable, Category="Somni|Nucleo")
	void PlaceForRound(const FVector& Location, const FRotator& Rotation);

	/** Punto de paso intermedio: el Núcleo va primero hacia él y después al altar. */
	UFUNCTION(BlueprintCallable, Category="Somni|Nucleo")
	void SetRouteWaypoint(const FVector& Waypoint);

	UFUNCTION(BlueprintCallable, Category="Somni|Nucleo")
	void ClearRouteWaypoint();

	UFUNCTION(BlueprintPure, Category="Somni|Nucleo")
	bool HasRouteWaypoint() const { return bHasWaypoint; }

	/** Ajustes del escenario de la ronda (multiplicadores sobre los valores base del Blueprint). */
	UFUNCTION(BlueprintCallable, Category="Somni|Nucleo")
	void ApplyScenarioTuning(float SpeedMultiplier, float EvadeMultiplier, float FleeWander);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Llamado por el steering justo antes de calcular: amenaza -> estado -> pesos. */
	void HandlePreSteering(float DeltaSeconds);

	AActor* ResolveThreat();
	void UpdateState(float Distance);
	void ConfigureSteering(float Distance);
	void UpdateVisuals(float DeltaSeconds);
	FLinearColor GetStateColor() const;

	/** Círculos de percepción (amarillo), pánico (rojo) y absorción (blanco) + texto de estado. */
	void DrawDebugCore() const;

	ESomniCoreState CurrentState = ESomniCoreState::Tranquilo;
	TWeakObjectPtr<AActor> CurrentThreat;
	TWeakObjectPtr<ASomniHunterAI> CachedHunter;
	float ThreatDistance = UE_BIG_NUMBER;
	float CurrentEvadeWeight = 0.f;

	FTransform HomeTransform;
	FLinearColor CurrentColor = FLinearColor::White;
	float BobTime = 0.f;
	FVector CoreMeshBaseLocation = FVector::ZeroVector;
	FRotator CoreMeshBaseRotation = FRotator::ZeroRotator;
	float SpinAngle = 0.f;

	/** Valores del Blueprint antes de aplicar el escenario. */
	float BaseMaxSpeed = 0.f;
	float BaseEvadeWeightMax = 0.f;
	float BaseFleeWanderWeight = 0.f;

	FVector RouteWaypoint = FVector::ZeroVector;
	bool bHasWaypoint = false;
	float WaypointSetTime = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;
};
