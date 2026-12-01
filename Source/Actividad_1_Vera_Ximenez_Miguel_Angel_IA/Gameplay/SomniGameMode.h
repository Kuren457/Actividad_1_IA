// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SomniGameMode.generated.h"

class ASomniCoreNPC;
class ASomniHunterAI;
class ASomniGoalAltar;

/** Cómo terminó una ronda. */
UENUM(BlueprintType)
enum class ESomniRoundResult : uint8
{
	Escape		UMETA(DisplayName="Escape (recomposición en el altar)"),
	Absorcion	UMETA(DisplayName="Absorción (jugador)"),
	Captura		UMETA(DisplayName="Captura (Cazador)"),
	Manual		UMETA(DisplayName="Reinicio manual")
};

/**
 * Reglas de Somnigraph: marcador (Escapes / Absorciones / Capturas), tiempo de ronda y reinicio.
 * BP_FirstPersonGameMode del template hereda de esta clase, así que conserva su configuración
 * (pawn, PlayerController, cámara...) y gana estas reglas.
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASomniGameMode();

	/** Acceso rápido al GameMode de Somnigraph (nullptr si el nivel usa otro). */
	static ASomniGameMode* Get(const UObject* WorldContextObject);

	// ------------------------------------------------------------------ Marcador

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Somni|Marcador")
	int32 Escapes = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Somni|Marcador")
	int32 Absorptions = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Somni|Marcador")
	int32 HunterCaptures = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Somni|Marcador")
	int32 RoundNumber = 1;

	// ------------------------------------------------------------------ Ronda

	/** Duración por defecto de los mensajes de evento en el HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Ronda", meta=(ClampMin="0"))
	float MessageDuration = 2.5f;

	/** Eventos de fin de ronda (para Blueprints: sonidos, efectos...). */
	UFUNCTION(BlueprintImplementableEvent, Category="Somni|Ronda")
	void OnRoundEnded(ESomniRoundResult Result);

	/** El Núcleo ha entrado en el altar: Escapes++ y reinicio. */
	UFUNCTION(BlueprintCallable, Category="Somni|Ronda")
	void NotifyCoreReachedAltar();

	/** El jugador ha absorbido al Núcleo (F): Absorciones++ y reinicio. */
	UFUNCTION(BlueprintCallable, Category="Somni|Ronda")
	void NotifyCoreAbsorbed();

	/** El Cazador ha atrapado al Núcleo: Capturas++ y reinicio. */
	UFUNCTION(BlueprintCallable, Category="Somni|Ronda")
	void NotifyCoreCaptured();

	/** Reinicio manual (R): no suma al marcador. */
	UFUNCTION(BlueprintCallable, Category="Somni|Ronda")
	void RestartRound();

	/** Segundos transcurridos en la ronda actual. */
	UFUNCTION(BlueprintPure, Category="Somni|Ronda")
	float GetRoundTime() const;

	/** Muestra un mensaje temporal en el HUD. */
	UFUNCTION(BlueprintCallable, Category="Somni|Ronda")
	void ShowMessage(const FString& Message, float Duration = -1.f);

	/** Mensaje actual del HUD (vacío si ha caducado). */
	UFUNCTION(BlueprintPure, Category="Somni|Ronda")
	FString GetCurrentMessage() const;

	// ------------------------------------------------------------------ Depuración (tecla G)

	/** La visualización de depuración empieza activada al darle a Play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug")
	bool bDebugEnabledAtStart = true;

	/** Cada cuánto se deja un punto del rastro de trayectoria. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug", meta=(ClampMin="0.02"))
	float TrailInterval = 0.1f;

	/** Segundos que dura cada punto del rastro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug", meta=(ClampMin="0"))
	float TrailDuration = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug", meta=(ClampMin="1"))
	float TrailPointSize = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug")
	FColor CoreTrailColor = FColor::Cyan;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug")
	FColor HunterTrailColor = FColor::Purple;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Debug")
	FColor PlayerTrailColor = FColor::White;

	/** Activa/desactiva toda la visualización de depuración (al desactivar se borran los rastros). */
	UFUNCTION(BlueprintCallable, Category="Somni|Debug")
	void SetDebugEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category="Somni|Debug")
	bool IsDebugEnabled() const;

	// ------------------------------------------------------------------ Actores de la partida

	UFUNCTION(BlueprintPure, Category="Somni")
	ASomniCoreNPC* GetCore() const;

	UFUNCTION(BlueprintPure, Category="Somni")
	ASomniHunterAI* GetHunter() const;

	UFUNCTION(BlueprintPure, Category="Somni")
	ASomniGoalAltar* GetAltar() const;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	void EndRound(ESomniRoundResult Result);
	void PerformRoundReset();
	void DrawTrails();

private:
	float TrailAccumulator = 0.f;

	mutable TWeakObjectPtr<ASomniCoreNPC> CachedCore;
	mutable TWeakObjectPtr<ASomniHunterAI> CachedHunter;
	mutable TWeakObjectPtr<ASomniGoalAltar> CachedAltar;

	float RoundStartTime = 0.f;
	bool bRoundEnding = false;

	FString CurrentMessage;
	float MessageEndTime = 0.f;
};
