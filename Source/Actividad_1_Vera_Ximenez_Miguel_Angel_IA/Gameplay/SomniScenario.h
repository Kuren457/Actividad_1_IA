// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "SomniScenario.generated.h"

/** Dónde aparece el Cazador respecto al Núcleo (eje "adelante" = del Núcleo hacia el altar). */
UENUM(BlueprintType)
enum class ESomniHunterSpawn : uint8
{
	Detras			UMETA(DisplayName="Detrás"),
	FlancoIzquierdo	UMETA(DisplayName="Flanco izquierdo"),
	FlancoDerecho	UMETA(DisplayName="Flanco derecho"),
	Emboscada		UMETA(DisplayName="Emboscada (entre el Núcleo y el altar)"),
	Aleatorio		UMETA(DisplayName="Aleatorio (cualquier dirección)")
};

/** Ruta que intenta seguir el Núcleo hacia el altar. */
UENUM(BlueprintType)
enum class ESomniCoreRoute : uint8
{
	Directa		UMETA(DisplayName="Directa"),
	Izquierda	UMETA(DisplayName="Rodeo por la izquierda"),
	Derecha		UMETA(DisplayName="Rodeo por la derecha"),
	Aleatoria	UMETA(DisplayName="Aleatoria (izquierda o derecha)")
};

/** Cómo se elige el escenario de cada ronda. */
UENUM(BlueprintType)
enum class ESomniScenarioSelection : uint8
{
	Barajada	UMETA(DisplayName="Barajada (todos salen antes de repetir)"),
	Aleatoria	UMETA(DisplayName="Aleatoria (sin repetir el anterior)"),
	Secuencial	UMETA(DisplayName="Secuencial (en orden)"),
	Fija		UMETA(DisplayName="Fija (FixedScenarioIndex)")
};

/**
 * Situación de persecución Cazador -> Núcleo. Cada ronda se elige una, de modo que cambian
 * el punto de aparición, la ruta y el "carácter" de los dos agentes. Todo sigue siendo steering:
 * aquí solo se cambian posiciones iniciales, pesos y límites.
 */
USTRUCT(BlueprintType)
struct FSomniChaseScenario
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario")
	FString Name = TEXT("Persecución");

	// ------------------------------------------------------------------ Aparición

	/** Radio del desplazamiento aleatorio del punto de inicio del Núcleo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Aparicion", meta=(ClampMin="0"))
	float CoreSpawnJitter = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Aparicion")
	ESomniHunterSpawn HunterSpawn = ESomniHunterSpawn::Detras;

	/** Distancia (XY) del Cazador al Núcleo al aparecer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Aparicion", meta=(ClampMin="150"))
	float HunterSpawnDistance = 450.f;

	/** Variación aleatoria (±grados) del ángulo de aparición del Cazador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Aparicion", meta=(ClampMin="0", ClampMax="180"))
	float HunterSpawnAngleJitter = 15.f;

	/** Segundos que el Cazador espera antes de empezar a perseguir (ventaja para el Núcleo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Aparicion", meta=(ClampMin="0"))
	float HunterStartDelay = 0.f;

	// ------------------------------------------------------------------ Núcleo

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Nucleo")
	ESomniCoreRoute CoreRoute = ESomniCoreRoute::Directa;

	/** Separación lateral del punto de paso de la ruta respecto a la línea Núcleo -> altar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Nucleo", meta=(ClampMin="0"))
	float RouteLateralOffset = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Nucleo", meta=(ClampMin="0.1"))
	float CoreSpeedMultiplier = 1.f;

	/** Multiplica EvadeWeightMax del Núcleo (más alto = huye con más decisión). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Nucleo", meta=(ClampMin="0"))
	float CoreEvadeMultiplier = 1.f;

	/** Peso de Wander mientras huye (Alerta/Pánico): >0 produce una huida en zigzag. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Nucleo", meta=(ClampMin="0"))
	float CoreFleeWander = 0.f;

	// ------------------------------------------------------------------ Cazador

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Cazador", meta=(ClampMin="0.1"))
	float HunterSpeedMultiplier = 1.f;

	/** Multiplica la fuerza máxima del Cazador (más alta = gira mejor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Cazador", meta=(ClampMin="0.1"))
	float HunterForceMultiplier = 1.f;

	/** Tiempo máximo de predicción de Pursuit (más alto = anticipa más, corta las curvas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Escenario|Cazador", meta=(ClampMin="0"))
	float HunterPredictionTime = 1.f;
};
