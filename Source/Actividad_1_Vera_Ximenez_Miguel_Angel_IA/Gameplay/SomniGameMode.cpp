// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Gameplay/SomniGameMode.h"

#include "SomniTypes.h"
#include "Agentes/SomniCoreNPC.h"
#include "Gameplay/SomniGoalAltar.h"
#include "Agentes/SomniHunterAI.h"
#include "Gameplay/SomniMovingObstacle.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	template <typename T>
	T* FindFirstActor(const UWorld* World)
	{
		if (World)
		{
			for (TActorIterator<T> It(World); It; ++It)
			{
				return *It;
			}
		}
		return nullptr;
	}
}

ASomniGameMode::ASomniGameMode()
{
	// AInfo desactiva el Tick por defecto.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

ASomniGameMode* ASomniGameMode::Get(const UObject* WorldContextObject)
{
	return Cast<ASomniGameMode>(UGameplayStatics::GetGameMode(WorldContextObject));
}

void ASomniGameMode::BeginPlay()
{
	Super::BeginPlay();

	RoundStartTime = GetWorld()->GetTimeSeconds();
	SomniDebug::SetEnabled(bDebugEnabledAtStart);

	if (!GetCore())
	{
		UE_LOG(LogSomni, Log, TEXT("SomniGameMode: este nivel no tiene Núcleo (las reglas de Somnigraph quedan inactivas)."));
	}
}

void ASomniGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SomniDebug::IsEnabled())
	{
		TrailAccumulator += DeltaSeconds;
		if (TrailAccumulator >= TrailInterval)
		{
			TrailAccumulator = 0.f;
			DrawTrails();
		}
	}
}

// ---------------------------------------------------------------------------- Depuración

void ASomniGameMode::SetDebugEnabled(bool bEnabled)
{
	SomniDebug::SetEnabled(bEnabled);
	if (!bEnabled)
	{
		FlushPersistentDebugLines(GetWorld()); // borra los rastros que quedaban
	}
}

bool ASomniGameMode::IsDebugEnabled() const
{
	return SomniDebug::IsEnabled();
}

void ASomniGameMode::DrawTrails()
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();

	// Solo en niveles de Somnigraph (con Núcleo): el nivel del template queda intacto.
	const ASomniCoreNPC* Core = GetCore();
	if (!Core)
	{
		return;
	}

	// Rastro de trayectoria: puntos que duran TrailDuration segundos.
	DrawDebugPoint(World, Core->GetActorLocation(), TrailPointSize, CoreTrailColor, false, TrailDuration, 0);
	if (const ASomniHunterAI* Hunter = GetHunter(); Hunter && Hunter->IsHunting())
	{
		DrawDebugPoint(World, Hunter->GetActorLocation(), TrailPointSize, HunterTrailColor, false, TrailDuration, 0);
	}
	if (const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		DrawDebugPoint(World, PlayerPawn->GetActorLocation() - FVector(0.0, 0.0, 40.0), TrailPointSize, PlayerTrailColor, false, TrailDuration, 0);
	}
#endif
}

// ---------------------------------------------------------------------------- Actores

ASomniCoreNPC* ASomniGameMode::GetCore() const
{
	if (!CachedCore.IsValid())
	{
		CachedCore = FindFirstActor<ASomniCoreNPC>(GetWorld());
	}
	return CachedCore.Get();
}

ASomniHunterAI* ASomniGameMode::GetHunter() const
{
	if (!CachedHunter.IsValid())
	{
		CachedHunter = FindFirstActor<ASomniHunterAI>(GetWorld());
	}
	return CachedHunter.Get();
}

ASomniGoalAltar* ASomniGameMode::GetAltar() const
{
	if (!CachedAltar.IsValid())
	{
		CachedAltar = FindFirstActor<ASomniGoalAltar>(GetWorld());
	}
	return CachedAltar.Get();
}

// ---------------------------------------------------------------------------- Ronda

void ASomniGameMode::NotifyCoreReachedAltar()
{
	EndRound(ESomniRoundResult::Escape);
}

void ASomniGameMode::NotifyCoreAbsorbed()
{
	EndRound(ESomniRoundResult::Absorcion);
}

void ASomniGameMode::NotifyCoreCaptured()
{
	EndRound(ESomniRoundResult::Captura);
}

void ASomniGameMode::RestartRound()
{
	EndRound(ESomniRoundResult::Manual);
}

float ASomniGameMode::GetRoundTime() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() - RoundStartTime : 0.f;
}

void ASomniGameMode::EndRound(ESomniRoundResult Result)
{
	// Evita contar dos veces si varios eventos llegan en el mismo frame.
	if (bRoundEnding)
	{
		return;
	}
	bRoundEnding = true;

	const float Duration = GetRoundTime();
	FString Message;
	switch (Result)
	{
	case ESomniRoundResult::Escape:
		++Escapes;
		Message = TEXT("¡Recomposición! El Núcleo ha llegado al altar");
		break;
	case ESomniRoundResult::Absorcion:
		++Absorptions;
		Message = TEXT("¡Núcleo absorbido!");
		break;
	case ESomniRoundResult::Captura:
		++HunterCaptures;
		Message = TEXT("El Cazador ha atrapado al Núcleo");
		break;
	case ESomniRoundResult::Manual:
		Message = TEXT("Ronda reiniciada");
		break;
	}

	UE_LOG(LogSomni, Log, TEXT("Ronda %d terminada: %s en %.1f s | Escapes %d  Absorciones %d  Capturas %d"),
		RoundNumber, *UEnum::GetValueAsString(Result), Duration, Escapes, Absorptions, HunterCaptures);

	ShowMessage(Message);
	OnRoundEnded(Result);

	// Reinicio en el siguiente frame (no teletransportar dentro de un evento de overlap).
	GetWorldTimerManager().SetTimerForNextTick(this, &ASomniGameMode::PerformRoundReset);
}

void ASomniGameMode::PerformRoundReset()
{
	if (ASomniCoreNPC* Core = GetCore())
	{
		Core->ResetToHome();
	}
	if (ASomniHunterAI* Hunter = GetHunter())
	{
		Hunter->ResetToHome();
	}
	for (TActorIterator<ASomniMovingObstacle> It(GetWorld()); It; ++It)
	{
		It->ResetObstacle();
	}

	// Jugadores a su PlayerStart.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PlayerController = It->Get();
		APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		AActor* Start = PlayerController ? FindPlayerStart(PlayerController) : nullptr;
		if (!Pawn || !Start)
		{
			continue;
		}

		const FRotator StartRotation(0.0, Start->GetActorRotation().Yaw, 0.0);
		Pawn->TeleportTo(Start->GetActorLocation(), StartRotation);
		PlayerController->SetControlRotation(StartRotation);
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			Character->GetCharacterMovement()->StopMovementImmediately();
		}
	}

	// Rastros nuevos para la nueva ronda.
	FlushPersistentDebugLines(GetWorld());

	++RoundNumber;
	RoundStartTime = GetWorld()->GetTimeSeconds();
	bRoundEnding = false;
}

// ---------------------------------------------------------------------------- Mensajes

void ASomniGameMode::ShowMessage(const FString& Message, float Duration)
{
	CurrentMessage = Message;
	MessageEndTime = GetWorld()->GetRealTimeSeconds() + (Duration >= 0.f ? Duration : MessageDuration);
}

FString ASomniGameMode::GetCurrentMessage() const
{
	const UWorld* World = GetWorld();
	return World && World->GetRealTimeSeconds() < MessageEndTime ? CurrentMessage : FString();
}
