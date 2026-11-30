// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SomniSteeringComponent.generated.h"

class UCharacterMovementComponent;

/** Se emite justo antes de calcular el steering de cada frame (el dueño ajusta aquí pesos y objetivos). */
DECLARE_MULTICAST_DELEGATE_OneParam(FSomniPreSteeringSignature, float /*DeltaTime*/);

/** Resultado de un sensor (line trace) de ObstacleAvoidance. Se guarda para depurar. */
USTRUCT(BlueprintType)
struct FSomniSensorReading
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Steering|Debug")
	FVector Start = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Steering|Debug")
	FVector End = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Steering|Debug")
	bool bHit = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Steering|Debug")
	FVector ImpactPoint = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Steering|Debug")
	FVector ImpactNormal = FVector::ZeroVector;

	/** 0 = impacto al final del sensor, 1 = impacto pegado al agente. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Steering|Debug")
	float Proximity = 0.f;
};

/**
 * Componente de steering (Reynolds) puro en C++, en el plano XY.
 *
 * Cada comportamiento devuelve una fuerza (velocidad deseada - velocidad actual).
 * CalculateSteering() las combina con suma ponderada truncada con prioridad:
 *   ObstacleAvoidance -> Evade -> Pursuit -> Arrive -> Wander
 * sin superar MaxForce; cuando el presupuesto se agota, el resto se descarta.
 *
 * En Tick: Accel = Fuerza / Mass; Velocity += Accel * dt (limitada a MaxSpeed);
 * se mueve con AddMovementInput(Velocity.GetSafeNormal(), Velocity.Size() / MaxSpeed)
 * y se orienta hacia la velocidad.
 *
 * El dueño (Núcleo, Cazador...) solo ajusta pesos y objetivos en OnPreSteering; este componente hace el resto.
 * Orden por frame: OnPreSteering (dueño) -> CalculateSteering -> integración -> CharacterMovement.
 */
UCLASS(ClassGroup=(Somni), meta=(BlueprintSpawnableComponent, DisplayName="Somni Steering"))
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API USomniSteeringComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USomniSteeringComponent();

	/** El dueño se suscribe para configurar pesos/objetivos en el mismo frame, justo antes del cálculo. */
	FSomniPreSteeringSignature OnPreSteering;

	// ------------------------------------------------------------------ Movimiento

	/** Velocidad máxima (uu/s). Se copia a MaxWalkSpeed del CharacterMovement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento", meta=(ClampMin="0"))
	float MaxSpeed = 520.f;

	/** Fuerza máxima de steering (límite de la suma ponderada). Más alta = gira y reacciona mejor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento", meta=(ClampMin="0"))
	float MaxForce = 2500.f;

	/** Masa del agente: Accel = Fuerza / Mass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento", meta=(ClampMin="0.01"))
	float Mass = 1.f;

	/** Velocidad actual del modelo de steering (plano XY). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category="Steering|Movimiento")
	FVector Velocity = FVector::ZeroVector;

	/** Rapidez con la que el actor gira hacia su velocidad (0 = instantáneo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento", meta=(ClampMin="0"))
	float RotationInterpSpeed = 10.f;

	/** Aceleración del CharacterMovementComponent (alta para que siga fielmente la velocidad de steering). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento", meta=(ClampMin="0"))
	float MovementComponentAcceleration = 8000.f;

	/** Si la velocidad real (p. ej. bloqueado por una pared) difiere mucho de la del modelo, se adopta la real. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento")
	bool bSyncWithMovementComponent = true;

	/** Si es false el componente calcula fuerzas pero no mueve al dueño. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Movimiento")
	bool bMoveOwner = true;

	// ------------------------------------------------------------------ Pesos (orden = prioridad)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Pesos", meta=(ClampMin="0"))
	float ObstacleAvoidanceWeight = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Pesos", meta=(ClampMin="0"))
	float EvadeWeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Pesos", meta=(ClampMin="0"))
	float PursuitWeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Pesos", meta=(ClampMin="0"))
	float ArriveWeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Pesos", meta=(ClampMin="0"))
	float WanderWeight = 0.f;

	// ------------------------------------------------------------------ Objetivos

	/** Amenaza de la que huir con Evade (si EvadeWeight > 0). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category="Steering|Objetivos")
	TObjectPtr<AActor> EvadeThreat;

	/** Objetivo a perseguir con Pursuit (si PursuitWeight > 0). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category="Steering|Objetivos")
	TObjectPtr<AActor> PursuitTarget;

	/** Destino de Arrive (si bHasArriveTarget y ArriveWeight > 0). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category="Steering|Objetivos")
	FVector ArriveTarget = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category="Steering|Objetivos")
	bool bHasArriveTarget = false;

	// ------------------------------------------------------------------ Arrive

	/** Radio en el que Arrive empieza a frenar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Arrive", meta=(ClampMin="0"))
	float ArriveSlowRadius = 300.f;

	/** Distancia a la que Arrive considera que ha llegado y solo frena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Arrive", meta=(ClampMin="0"))
	float ArriveStopRadius = 10.f;

	// ------------------------------------------------------------------ Pursuit / Evade

	/** Límite del tiempo de predicción T = distancia / (MaxSpeed + velocidad del objetivo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Pursuit y Evade", meta=(ClampMin="0"))
	float MaxPredictionTime = 1.0f;

	// ------------------------------------------------------------------ Wander (círculo de Reynolds)

	/** Distancia del círculo de wander por delante del agente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Wander", meta=(ClampMin="0"))
	float WanderDistance = 240.f;

	/** Radio del círculo de wander. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Wander", meta=(ClampMin="0"))
	float WanderRadius = 120.f;

	/** Desplazamiento aleatorio máximo del punto de wander por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Wander", meta=(ClampMin="0"))
	float WanderJitter = 400.f;

	// ------------------------------------------------------------------ Obstacle Avoidance (3 sensores)

	/** Longitud mínima del sensor central (con el agente parado). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0"))
	float SensorMinLength = 120.f;

	/** El sensor central crece con la velocidad: Longitud = SensorMinLength + Velocidad * SensorLookAheadTime. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0"))
	float SensorLookAheadTime = 0.75f;

	/** Ángulo de los sensores laterales respecto al rumbo (±). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0", ClampMax="90"))
	float SideSensorAngle = 30.f;

	/** Longitud de los sensores laterales como fracción del central (más cortos). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0", ClampMax="1"))
	float SideSensorLengthRatio = 0.6f;

	/** Peso relativo de los sensores laterales frente al central. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0"))
	float SideSensorWeight = 0.75f;

	/** Fuerza de repulsión (en múltiplos de MaxSpeed) cuando el impacto está pegado al agente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0"))
	float AvoidanceStrength = 2.f;

	/** Componente tangencial del sensor central (ayuda a rodear el obstáculo en choques frontales). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance", meta=(ClampMin="0"))
	float AvoidanceTangentialFactor = 0.6f;

	/** Altura de los sensores respecto al centro del actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance")
	float SensorHeightOffset = 0.f;

	/** Canal de los line traces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance")
	TEnumAsByte<ECollisionChannel> SensorChannel = ECC_Visibility;

	/** Los sensores ignoran al pawn del jugador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance")
	bool bIgnorePlayerPawn = true;

	/** Actores extra que los sensores ignoran (el propio actor siempre se ignora). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Obstacle Avoidance")
	TArray<TObjectPtr<AActor>> IgnoredActors;

	// ------------------------------------------------------------------ Depuración

	/** Dibuja velocidad, fuerzas, sensores y predicción cuando la depuración global (G) está activa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Debug")
	bool bDrawDebug = true;

	/** Escala de las flechas de fuerza (uu por unidad de fuerza). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Debug", meta=(ClampMin="0"))
	float ForceArrowScale = 0.2f;

	/** Escala de la flecha de velocidad. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Debug", meta=(ClampMin="0"))
	float VelocityArrowScale = 0.5f;

	/** Altura extra de las flechas sobre el centro del actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Debug")
	float DebugHeightOffset = 10.f;

	/** Última fuerza (ya ponderada) de cada comportamiento. Cero si no se evaluó en el último frame. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastAvoidanceForce = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastEvadeForce = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastPursuitForce = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastArriveForce = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastWanderForce = FVector::ZeroVector;

	/** Fuerza total aplicada (truncada a MaxForce). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastTotalForce = FVector::ZeroVector;

	/** Última posición predicha por Pursuit/Evade. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	FVector LastPredictedPosition = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	bool bHasPrediction = false;

	/** Lecturas de los 3 sensores del último frame (0 = central, 1 = derecho, 2 = izquierdo). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Steering|Debug")
	TArray<FSomniSensorReading> Sensors;

	// ------------------------------------------------------------------ Comportamientos

	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector Seek(const FVector& Target) const;

	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector Flee(const FVector& Target) const;

	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector Arrive(const FVector& Target, float SlowRadius) const;

	/** Seek hacia la posición futura del objetivo. */
	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector Pursuit(AActor* Target);

	/** Flee desde la posición futura de la amenaza. */
	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector Evade(AActor* Threat);

	/** Wander con el círculo de Reynolds (WanderDistance, WanderRadius, WanderJitter). */
	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector Wander();

	/** 3 sensores por line trace (central + laterales a ±SideSensorAngle). */
	UFUNCTION(BlueprintCallable, Category="Steering|Comportamientos")
	FVector ObstacleAvoidance();

	/** Suma ponderada truncada con prioridad de todos los comportamientos activos. */
	UFUNCTION(BlueprintCallable, Category="Steering")
	FVector CalculateSteering();

	/** Integra una fuerza y mueve/orienta al dueño. */
	UFUNCTION(BlueprintCallable, Category="Steering")
	void ApplySteeringForce(const FVector& Force, float DeltaTime);

	/** Pone la velocidad a cero y limpia el estado interno (p. ej. al reiniciar la ronda). */
	UFUNCTION(BlueprintCallable, Category="Steering")
	void ResetSteering();

	/** Posición futura de otro actor: Pos + Vel * T, con T = dist / (MaxSpeed + |Vel|) limitado por MaxPredictionTime. */
	UFUNCTION(BlueprintPure, Category="Steering")
	FVector PredictFuturePosition(const AActor* Other) const;

	UFUNCTION(BlueprintPure, Category="Steering")
	FVector GetAgentLocation() const;

	/** Dirección actual en XY (velocidad o, si está parado, el forward del actor). */
	UFUNCTION(BlueprintPure, Category="Steering")
	FVector GetHeading() const;

	/** Dibuja velocidad (verde), fuerzas, sensores y predicción. */
	UFUNCTION(BlueprintCallable, Category="Steering|Debug")
	void DrawDebugSteering() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	bool HasForceBudget(const FVector& RunningTotal) const;
	bool AccumulateForce(FVector& RunningTotal, const FVector& ForceToAdd) const;
	void SyncMovementComponent();

	/** Punto de wander en el espacio local del círculo. */
	FVector WanderTargetLocal = FVector::ZeroVector;
	FVector LastWanderCircleCenter = FVector::ZeroVector;
	FVector LastWanderPoint = FVector::ZeroVector;

	/** Lado preferido para rodear obstáculos en choques frontales (+1 derecha, -1 izquierda). */
	float AvoidSideMemory = 1.f;

	float CurrentDeltaTime = 0.f;

	TWeakObjectPtr<UCharacterMovementComponent> CachedMovement;
};
