// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Gameplay/SomniGameMode.h"

#include "SomniTypes.h"
#include "Agentes/SomniCoreNPC.h"
#include "Gameplay/SomniGoalAltar.h"
#include "Agentes/SomniHunterAI.h"
#include "Gameplay/SomniMovingObstacle.h"

#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "HAL/PlatformTime.h"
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

	// Escenarios por defecto (editables en el Blueprint del GameMode).
	auto AddScenario = [this](const TCHAR* Name) -> FSomniChaseScenario&
	{
		FSomniChaseScenario& Scenario = Scenarios.AddDefaulted_GetRef();
		Scenario.Name = Name;
		return Scenario;
	};

	{	// La persecución de siempre, pero con algo de variación en la salida.
		FSomniChaseScenario& S = AddScenario(TEXT("Persecución clásica"));
		S.HunterSpawn = ESomniHunterSpawn::Detras;
		S.HunterSpawnDistance = 450.f;
	}
	{	// Entra por la izquierda: el Núcleo se abre por la derecha.
		FSomniChaseScenario& S = AddScenario(TEXT("Flanqueo por la izquierda"));
		S.HunterSpawn = ESomniHunterSpawn::FlancoIzquierdo;
		S.HunterSpawnDistance = 650.f;
		S.CoreRoute = ESomniCoreRoute::Derecha;
	}
	{	// Entra por la derecha: el Núcleo se abre por la izquierda.
		FSomniChaseScenario& S = AddScenario(TEXT("Flanqueo por la derecha"));
		S.HunterSpawn = ESomniHunterSpawn::FlancoDerecho;
		S.HunterSpawnDistance = 650.f;
		S.CoreRoute = ESomniCoreRoute::Izquierda;
	}
	{	// El Cazador espera entre el Núcleo y el altar: el Núcleo tiene que esquivarlo.
		FSomniChaseScenario& S = AddScenario(TEXT("Emboscada"));
		S.HunterSpawn = ESomniHunterSpawn::Emboscada;
		S.HunterSpawnDistance = 1300.f;
		S.HunterSpawnAngleJitter = 10.f;
		S.HunterStartDelay = 0.6f;
		S.HunterPredictionTime = 1.4f;
		S.CoreRoute = ESomniCoreRoute::Aleatoria;
		S.CoreEvadeMultiplier = 1.15f;
	}
	{	// El Núcleo huye en zigzag (Wander durante la huida).
		FSomniChaseScenario& S = AddScenario(TEXT("Huida errática"));
		S.HunterSpawn = ESomniHunterSpawn::Detras;
		S.HunterSpawnDistance = 550.f;
		S.HunterSpawnAngleJitter = 40.f;
		S.CoreRoute = ESomniCoreRoute::Aleatoria;
		S.CoreFleeWander = 0.9f;
		S.CoreEvadeMultiplier = 0.85f;
	}
	{	// Cazador rápido, ágil y que anticipa: suele acabar en captura.
		FSomniChaseScenario& S = AddScenario(TEXT("Cazador implacable"));
		S.HunterSpawn = ESomniHunterSpawn::Aleatorio;
		S.HunterSpawnDistance = 650.f;
		S.HunterSpeedMultiplier = 1.1f;
		S.HunterForceMultiplier = 1.7f;
		S.HunterPredictionTime = 1.6f;
	}
	{	// El Cazador tarda en arrancar: el Núcleo suele escapar.
		FSomniChaseScenario& S = AddScenario(TEXT("Ventaja inicial"));
		S.HunterSpawn = ESomniHunterSpawn::Detras;
		S.HunterSpawnDistance = 350.f;
		S.HunterStartDelay = 1.5f;
		S.CoreRoute = ESomniCoreRoute::Aleatoria;
		S.CoreSpeedMultiplier = 1.05f;
	}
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
		return;
	}

	// Semilla: fija para repetir una partida concreta, o distinta en cada Play.
	const int32 Seed = ScenarioSeed != 0
		? ScenarioSeed
		: static_cast<int32>(FPlatformTime::Cycles() ^ GetTypeHash(FDateTime::Now().GetTicks()));
	ScenarioStream.Initialize(Seed);
	UE_LOG(LogSomni, Log, TEXT("SomniGameMode: semilla de escenarios %d (ponla en ScenarioSeed para repetir esta partida)."), Seed);

	// En el siguiente frame: así el Núcleo y el Cazador ya han guardado su Home y sus valores base.
	GetWorldTimerManager().SetTimerForNextTick(this, &ASomniGameMode::StartRoundScenario);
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

	// Nueva situación de persecución para la nueva ronda.
	++RoundNumber;
	StartRoundScenario();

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

// ---------------------------------------------------------------------------- Escenarios

const FSomniChaseScenario* ASomniGameMode::GetCurrentScenario() const
{
	return Scenarios.IsValidIndex(CurrentScenarioIndex) ? &Scenarios[CurrentScenarioIndex] : nullptr;
}

FString ASomniGameMode::GetCurrentScenarioLabel() const
{
	const FSomniChaseScenario* Scenario = GetCurrentScenario();
	return Scenario ? FString::Printf(TEXT("%s (%d/%d)"), *Scenario->Name, CurrentScenarioIndex + 1, Scenarios.Num()) : FString();
}

int32 ASomniGameMode::PickScenarioIndex()
{
	const int32 Num = Scenarios.Num();
	if (Num == 0)
	{
		return INDEX_NONE;
	}
	if (Num == 1)
	{
		return 0;
	}

	switch (ScenarioSelection)
	{
	case ESomniScenarioSelection::Fija:
		return FMath::Clamp(FixedScenarioIndex, 0, Num - 1);

	case ESomniScenarioSelection::Secuencial:
		return Scenarios.IsValidIndex(CurrentScenarioIndex) ? (CurrentScenarioIndex + 1) % Num : 0;

	case ESomniScenarioSelection::Aleatoria:
	{
		int32 Index = ScenarioStream.RandRange(0, Num - 1);
		if (Index == CurrentScenarioIndex)
		{
			Index = (Index + ScenarioStream.RandRange(1, Num - 1)) % Num; // nunca el mismo dos veces seguidas
		}
		return Index;
	}

	case ESomniScenarioSelection::Barajada:
	default:
	{
		// "Bolsa" barajada: salen todos antes de repetir ninguno.
		ScenarioBag.RemoveAll([Num](int32 Index) { return Index >= Num; });
		if (ScenarioBag.Num() == 0)
		{
			for (int32 Index = 0; Index < Num; ++Index)
			{
				ScenarioBag.Add(Index);
			}
			for (int32 Index = Num - 1; Index > 0; --Index)
			{
				ScenarioBag.Swap(Index, ScenarioStream.RandRange(0, Index));
			}
			// Al empezar bolsa nueva, que no repita el último de la anterior.
			if (ScenarioBag.Last() == CurrentScenarioIndex)
			{
				ScenarioBag.Swap(0, ScenarioBag.Num() - 1);
			}
		}
		return ScenarioBag.Pop();
	}
	}
}

float ASomniGameMode::GetReferenceFloorZ() const
{
	const ASomniCoreNPC* Core = GetCore();
	if (!Core)
	{
		return 0.f;
	}
	return Core->GetHomeLocation().Z - Core->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}

bool ASomniGameMode::FindSpawnLocation(const FVector& Desired, float CapsuleRadius, float CapsuleHalfHeight, FVector& OutLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SomniScenarioSpawn), false);
	Params.AddIgnoredActor(GetCore());
	Params.AddIgnoredActor(GetHunter());
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Params.AddIgnoredActor(PlayerPawn);
	}

	// 1) Tiene que haber suelo transitable a la altura del Núcleo (no agua, ni tejados, ni encima de rocas).
	const float FloorZ = GetReferenceFloorZ();
	FHitResult Hit;
	const FVector TraceStart(Desired.X, Desired.Y, FloorZ + 400.0);
	const FVector TraceEnd(Desired.X, Desired.Y, FloorZ - 400.0);
	if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params)
		|| Hit.ImpactNormal.Z < 0.7
		|| FMath::Abs(Hit.ImpactPoint.Z - FloorZ) > MaxSpawnFloorStep)
	{
		return false;
	}

	// 2) La cápsula (con margen) no puede solaparse con nada que bloquee pawns.
	const FVector Location(Desired.X, Desired.Y, Hit.ImpactPoint.Z + CapsuleHalfHeight + 2.0);
	if (World->OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeCapsule(CapsuleRadius + 15.f, CapsuleHalfHeight), Params))
	{
		return false;
	}

	OutLocation = Location;
	return true;
}

void ASomniGameMode::StartRoundScenario()
{
	ASomniCoreNPC* Core = GetCore();
	if (!Core)
	{
		return;
	}

	CurrentScenarioIndex = PickScenarioIndex();
	const FSomniChaseScenario* Scenario = GetCurrentScenario();
	if (!Scenario)
	{
		return;
	}

	const ASomniGoalAltar* Altar = GetAltar();
	float CoreRadius = 0.f;
	float CoreHalfHeight = 0.f;
	Core->GetCapsuleComponent()->GetScaledCapsuleSize(CoreRadius, CoreHalfHeight);

	// --- Núcleo: carácter, punto de salida y ruta.
	Core->ApplyScenarioTuning(Scenario->CoreSpeedMultiplier, Scenario->CoreEvadeMultiplier, Scenario->CoreFleeWander);

	const FVector Home = Core->GetHomeLocation();
	FVector Start = Home;
	if (Scenario->CoreSpawnJitter > 0.f)
	{
		for (int32 Attempt = 0; Attempt < 10; ++Attempt)
		{
			const float Angle = ScenarioStream.FRandRange(0.f, 2.f * PI);
			const float Radius = Scenario->CoreSpawnJitter * FMath::Sqrt(ScenarioStream.FRand());
			FVector Found;
			if (FindSpawnLocation(Home + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0), CoreRadius, CoreHalfHeight, Found))
			{
				Start = Found;
				break;
			}
		}
	}

	const FVector ToAltar = Altar ? SomniMath::Flat(Altar->GetActorLocation() - Start) : FVector::ZeroVector;
	const FRotator StartRotation = ToAltar.IsNearlyZero() ? Core->GetActorRotation() : ToAltar.Rotation();
	Core->PlaceForRound(Start, StartRotation);

	FString RouteLabel = TEXT("directa");
	if (Altar && Scenario->CoreRoute != ESomniCoreRoute::Directa && !ToAltar.IsNearlyZero())
	{
		float Side = 1.f; // +1 derecha, -1 izquierda
		switch (Scenario->CoreRoute)
		{
		case ESomniCoreRoute::Izquierda:	Side = -1.f; break;
		case ESomniCoreRoute::Derecha:		Side = 1.f; break;
		default:							Side = ScenarioStream.FRand() < 0.5f ? -1.f : 1.f; break;
		}

		// Punto de paso a media distancia, desplazado a un lado (si ahí no hay suelo libre, se acerca a la línea).
		const FVector Right = FVector::CrossProduct(FVector::UpVector, ToAltar.GetSafeNormal());
		bool bPlaced = false;
		for (const float Along : { 0.5f, 0.4f, 0.6f })
		{
			for (const float Scale : { 1.f, 0.75f, 0.5f })
			{
				const FVector Candidate = Start + ToAltar * Along + Right * (Side * Scenario->RouteLateralOffset * Scale);
				FVector Found;
				if (FindSpawnLocation(Candidate, CoreRadius, CoreHalfHeight, Found))
				{
					Core->SetRouteWaypoint(Found);
					RouteLabel = Side < 0.f ? TEXT("por la izquierda") : TEXT("por la derecha");
					bPlaced = true;
					break;
				}
			}
			if (bPlaced)
			{
				break;
			}
		}
	}

	// --- Cazador: carácter y, si está cazando, posición.
	if (ASomniHunterAI* Hunter = GetHunter())
	{
		Hunter->ApplyScenarioTuning(Scenario->HunterSpeedMultiplier, Scenario->HunterForceMultiplier, Scenario->HunterPredictionTime);
		if (Hunter->IsHunting())
		{
			PlaceHunterForCurrentScenario();
		}
	}

	UE_LOG(LogSomni, Log, TEXT("Ronda %d · Escenario: %s · ruta %s"), RoundNumber, *GetCurrentScenarioLabel(), *RouteLabel);
}

void ASomniGameMode::PlaceHunterForCurrentScenario()
{
	const FSomniChaseScenario* Scenario = GetCurrentScenario();
	ASomniCoreNPC* Core = GetCore();
	ASomniHunterAI* Hunter = GetHunter();
	if (!Scenario || !Core || !Hunter)
	{
		return;
	}

	// Ejes de la ronda: "adelante" = del Núcleo hacia el altar.
	const FVector CoreLocation = Core->GetActorLocation();
	const ASomniGoalAltar* Altar = GetAltar();
	FVector Forward = Altar ? SomniMath::Flat(Altar->GetActorLocation() - CoreLocation).GetSafeNormal() : FVector::ZeroVector;
	if (Forward.IsNearlyZero())
	{
		Forward = SomniMath::Flat(Core->GetActorForwardVector()).GetSafeNormal();
	}
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}

	// Ángulo respecto a "adelante" (+ = derecha en UE).
	float BaseAngle = 180.f;
	switch (Scenario->HunterSpawn)
	{
	case ESomniHunterSpawn::Detras:				BaseAngle = 180.f; break;
	case ESomniHunterSpawn::FlancoIzquierdo:	BaseAngle = -105.f; break;
	case ESomniHunterSpawn::FlancoDerecho:		BaseAngle = 105.f; break;
	case ESomniHunterSpawn::Emboscada:			BaseAngle = 0.f; break;
	case ESomniHunterSpawn::Aleatorio:			BaseAngle = ScenarioStream.FRandRange(-180.f, 180.f); break;
	}
	BaseAngle += ScenarioStream.FRandRange(-Scenario->HunterSpawnAngleJitter, Scenario->HunterSpawnAngleJitter);

	float Distance = Scenario->HunterSpawnDistance;
	if (Scenario->HunterSpawn == ESomniHunterSpawn::Emboscada && Altar)
	{
		// Entre los dos, pero sin taponar el altar.
		Distance = FMath::Min(Distance, 0.6f * static_cast<float>(FVector::Dist2D(CoreLocation, Altar->GetActorLocation())));
	}
	Distance = FMath::Max(Distance, Hunter->CaptureRadius + 200.f);

	float HunterRadius = 0.f;
	float HunterHalfHeight = 0.f;
	Hunter->GetCapsuleComponent()->GetScaledCapsuleSize(HunterRadius, HunterHalfHeight);

	// Primero el ángulo pedido; si no hay hueco, ángulos cercanos y otras distancias.
	FVector SpawnLocation = Hunter->GetHomeLocation();
	bool bFound = false;
	for (const float AngleOffset : { 0.f, 20.f, -20.f, 40.f, -40.f, 65.f, -65.f, 90.f, -90.f })
	{
		for (const float DistanceScale : { 1.f, 0.8f, 1.25f, 0.6f })
		{
			const FVector Direction = Forward.RotateAngleAxis(BaseAngle + AngleOffset, FVector::UpVector);
			if (FindSpawnLocation(CoreLocation + Direction * (Distance * DistanceScale), HunterRadius, HunterHalfHeight, SpawnLocation))
			{
				bFound = true;
				break;
			}
		}
		if (bFound)
		{
			break;
		}
	}

	if (!bFound)
	{
		UE_LOG(LogSomni, Warning, TEXT("Escenario %s: no hay hueco para el Cazador; aparece en su punto de inicio."), *Scenario->Name);
		SpawnLocation = Hunter->GetHomeLocation();
	}

	const FVector ToCore = SomniMath::Flat(CoreLocation - SpawnLocation);
	Hunter->PlaceForRound(SpawnLocation, ToCore.Rotation(), Scenario->HunterStartDelay);
}
