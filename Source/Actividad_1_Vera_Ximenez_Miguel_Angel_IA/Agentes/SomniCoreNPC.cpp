// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Agentes/SomniCoreNPC.h"

#include "SomniTypes.h"
#include "Gameplay/SomniGameMode.h"
#include "Gameplay/SomniGoalAltar.h"
#include "Agentes/SomniHunterAI.h"
#include "Steering/SomniSteeringComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASomniCoreNPC::ASomniCoreNPC()
{
	PrimaryActorTick.bCanEverTick = true;

	// Sin controlador: el CharacterMovement simula igualmente y el steering decide la orientación.
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 60.f);
	GetCapsuleComponent()->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);

	// Esfera emisiva (malla básica del motor, sustituible desde el Blueprint hijo).
	CoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreMesh"));
	CoreMesh->SetupAttachment(GetCapsuleComponent());
	CoreMesh->SetRelativeScale3D(FVector(0.8f));
	CoreMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	CoreMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		CoreMesh->SetStaticMesh(SphereMesh.Object);
	}

	CoreLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CoreLight"));
	CoreLight->SetupAttachment(CoreMesh);
	CoreLight->SetIntensityUnits(ELightUnits::Candelas);
	CoreLight->SetIntensity(30.f);
	CoreLight->SetAttenuationRadius(450.f);
	CoreLight->SetCastShadows(false);
	CoreLight->SetLightColor(ColorTranquilo);

	// Steering: algo más lento que el jugador (600) pero con mucha más fuerza de giro.
	Steering = CreateDefaultSubobject<USomniSteeringComponent>(TEXT("Steering"));
	Steering->MaxSpeed = 520.f;
	Steering->MaxForce = 2500.f;
	Steering->Mass = 1.f;
	Steering->ObstacleAvoidanceWeight = 3.f;
	Steering->ArriveSlowRadius = 250.f;
	Steering->MaxPredictionTime = 1.f;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bRunPhysicsWithNoController = true;
	Movement->MaxWalkSpeed = Steering->MaxSpeed;
	Movement->MaxAcceleration = Steering->MovementComponentAcceleration;
	Movement->BrakingDecelerationWalking = 4000.f;
	Movement->bOrientRotationToMovement = false;
	Movement->bUseControllerDesiredRotation = false;
}

void ASomniCoreNPC::BeginPlay()
{
	Super::BeginPlay();

	HomeTransform = GetActorTransform();
	CoreMeshBaseLocation = CoreMesh->GetRelativeLocation();
	CoreMeshBaseRotation = CoreMesh->GetRelativeRotation();

	BaseMaxSpeed = Steering->MaxSpeed;
	BaseEvadeWeightMax = EvadeWeightMax;
	BaseFleeWanderWeight = FleeWanderWeight;

	if (!GoalAltar)
	{
		for (TActorIterator<ASomniGoalAltar> It(GetWorld()); It; ++It)
		{
			GoalAltar = *It;
			break;
		}
	}

	// Percepción y pesos se recalculan dentro del tick del steering, justo antes de combinar fuerzas.
	Steering->OnPreSteering.AddUObject(this, &ASomniCoreNPC::HandlePreSteering);

	DynamicMaterial = CoreMesh->CreateDynamicMaterialInstance(0, CoreMaterial);
	CurrentColor = GetStateColor();
	UpdateVisuals(0.f);

	if (!GoalAltar)
	{
		UE_LOG(LogSomni, Warning, TEXT("%s: no hay ningún ASomniGoalAltar en el nivel; el Núcleo no tiene destino."), *GetName());
	}
}

// ---------------------------------------------------------------------------- Lógica por frame

void ASomniCoreNPC::HandlePreSteering(float DeltaSeconds)
{
	AActor* Threat = ResolveThreat();
	ThreatDistance = Threat ? FVector::Dist2D(GetActorLocation(), Threat->GetActorLocation()) : UE_BIG_NUMBER;

	UpdateState(ThreatDistance);
	ConfigureSteering(ThreatDistance);
}

void ASomniCoreNPC::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateVisuals(DeltaSeconds);

	if (SomniDebug::IsEnabled())
	{
		DrawDebugCore();
	}
}

void ASomniCoreNPC::DrawDebugCore() const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Círculos en el suelo.
	const FVector Ground = GetActorLocation() - FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 3.0);
	const FVector AxisX(1.0, 0.0, 0.0);
	const FVector AxisY(0.0, 1.0, 0.0);
	DrawDebugCircle(World, Ground, PerceptionRadius, 72, FColor::Yellow, false, -1.f, 0, 3.f, AxisX, AxisY, false);
	DrawDebugCircle(World, Ground, PanicRadius, 56, FColor::Red, false, -1.f, 0, 3.f, AxisX, AxisY, false);
	DrawDebugCircle(World, Ground, AbsorbRadius, 40, FColor::White, false, -1.f, 0, 2.f, AxisX, AxisY, false);

	// Punto de paso de la ruta del escenario (cian) y la línea hasta él.
	if (bHasWaypoint)
	{
		const FVector WaypointGround(RouteWaypoint.X, RouteWaypoint.Y, Ground.Z);
		DrawDebugCircle(World, WaypointGround, WaypointReachRadius, 32, FColor::Cyan, false, -1.f, 0, 2.f, AxisX, AxisY, false);
		DrawDebugLine(World, Ground, WaypointGround, FColor::Cyan, false, -1.f, 0, 1.f);
	}

	// Texto con el estado sobre el Núcleo (posición relativa al actor; dura un frame).
	const FString Label = FString::Printf(TEXT("%s  |  Evade x%.2f  |  d=%.0f"),
		*GetCoreStateName(), CurrentEvadeWeight, ThreatDistance < UE_BIG_NUMBER * 0.5f ? ThreatDistance : 0.f);
	DrawDebugString(World, FVector(0.0, 0.0, 120.0), Label, const_cast<ASomniCoreNPC*>(this), GetStateColor().ToFColor(true), 0.f, true, 1.2f);
#endif
}

AActor* ASomniCoreNPC::ResolveThreat()
{
	// El Cazador (modo de prueba) sustituye al jugador como amenaza mientras está activo.
	if (!CachedHunter.IsValid())
	{
		if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
		{
			CachedHunter = GameMode->GetHunter();
		}
		else
		{
			for (TActorIterator<ASomniHunterAI> It(GetWorld()); It; ++It)
			{
				CachedHunter = *It;
				break;
			}
		}
	}

	AActor* Threat = nullptr;
	if (CachedHunter.IsValid() && CachedHunter->IsHunting())
	{
		Threat = CachedHunter.Get();
	}
	else
	{
		Threat = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	CurrentThreat = Threat;
	return Threat;
}

void ASomniCoreNPC::UpdateState(float Distance)
{
	const ESomniCoreState Previous = CurrentState;

	switch (CurrentState)
	{
	case ESomniCoreState::Tranquilo:
		if (Distance < PanicRadius)
		{
			CurrentState = ESomniCoreState::Panico;
		}
		else if (Distance < PerceptionRadius)
		{
			CurrentState = ESomniCoreState::Alerta;
		}
		break;

	case ESomniCoreState::Alerta:
		if (Distance < PanicRadius)
		{
			CurrentState = ESomniCoreState::Panico;
		}
		else if (Distance > PerceptionRadius + StateHysteresis)
		{
			CurrentState = ESomniCoreState::Tranquilo;
		}
		break;

	case ESomniCoreState::Panico:
		if (Distance > PanicRadius + StateHysteresis)
		{
			CurrentState = Distance < PerceptionRadius ? ESomniCoreState::Alerta : ESomniCoreState::Tranquilo;
		}
		break;
	}

	if (CurrentState != Previous)
	{
		UE_LOG(LogSomni, Verbose, TEXT("Núcleo: %s (distancia %.0f)"), *GetCoreStateName(), Distance);
	}
}

void ASomniCoreNPC::ConfigureSteering(float Distance)
{
	if (!Steering)
	{
		return;
	}

	Steering->bHasArriveTarget = GoalAltar != nullptr;
	if (GoalAltar)
	{
		const FVector AltarLocation = GoalAltar->GetActorLocation();

		// Ruta del escenario: primero el punto de paso y después el altar. El punto se abandona al
		// alcanzarlo o si la huida ya ha dejado al Núcleo más cerca del altar que el propio punto.
		if (bHasWaypoint)
		{
			const FVector Here = GetActorLocation();
			if (FVector::Dist2D(Here, RouteWaypoint) <= WaypointReachRadius
				|| FVector::Dist2D(Here, AltarLocation) < FVector::Dist2D(RouteWaypoint, AltarLocation)
				|| (WaypointTimeout > 0.f && GetWorld()->GetTimeSeconds() - WaypointSetTime > WaypointTimeout))
			{
				bHasWaypoint = false;
			}
		}

		Steering->ArriveTarget = bHasWaypoint ? RouteWaypoint : AltarLocation;
	}
	Steering->EvadeThreat = CurrentThreat.Get();
	Steering->PursuitWeight = 0.f;

	// Cercanía continua 0..1 (0 en el borde de percepción, 1 pegado a la amenaza).
	const float Closeness = CurrentThreat.IsValid() && PerceptionRadius > 0.f
		? FMath::Clamp(1.f - Distance / PerceptionRadius, 0.f, 1.f)
		: 0.f;
	const float ContinuousEvade = EvadeWeightMax * FMath::Pow(Closeness, EvadeCurveExponent);

	switch (CurrentState)
	{
	case ESomniCoreState::Tranquilo:
		Steering->ArriveWeight = ArriveWeightTranquilo;
		Steering->WanderWeight = WanderWeightTranquilo;
		Steering->EvadeWeight = 0.f;
		break;

	case ESomniCoreState::Alerta:
		Steering->ArriveWeight = ArriveWeightAlerta;
		Steering->WanderWeight = FleeWanderWeight; // 0 salvo en escenarios de huida errática
		Steering->EvadeWeight = ContinuousEvade; // suave: la cercanía aún es baja
		break;

	case ESomniCoreState::Panico:
		Steering->ArriveWeight = ArriveWeightPanico;
		Steering->WanderWeight = FleeWanderWeight;
		Steering->EvadeWeight = ContinuousEvade; // fuerte: crece hasta EvadeWeightMax
		break;
	}

	CurrentEvadeWeight = Steering->EvadeWeight;
}

// ---------------------------------------------------------------------------- Reglas

bool ASomniCoreNPC::CanBeAbsorbedBy(const APawn* Absorber) const
{
	return Absorber && FVector::Dist2D(GetActorLocation(), Absorber->GetActorLocation()) <= AbsorbRadius;
}

bool ASomniCoreNPC::TryAbsorb(APawn* Absorber)
{
	if (!CanBeAbsorbedBy(Absorber))
	{
		return false;
	}

	UE_LOG(LogSomni, Log, TEXT("Núcleo absorbido por %s"), *GetNameSafe(Absorber));
	if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		GameMode->NotifyCoreAbsorbed();
	}
	else
	{
		ResetToHome();
	}
	return true;
}

void ASomniCoreNPC::ResetToHome()
{
	SetActorLocationAndRotation(HomeTransform.GetLocation(), HomeTransform.GetRotation(), false, nullptr, ETeleportType::ResetPhysics);
	if (Steering)
	{
		Steering->ResetSteering();
	}
	CurrentState = ESomniCoreState::Tranquilo;
	CurrentColor = GetStateColor();
	ClearRouteWaypoint();
}

void ASomniCoreNPC::PlaceForRound(const FVector& Location, const FRotator& Rotation)
{
	SetActorLocationAndRotation(Location, FRotator(0.0, Rotation.Yaw, 0.0), false, nullptr, ETeleportType::ResetPhysics);
	if (Steering)
	{
		Steering->ResetSteering();
	}
}

void ASomniCoreNPC::SetRouteWaypoint(const FVector& Waypoint)
{
	RouteWaypoint = Waypoint;
	bHasWaypoint = true;
	WaypointSetTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

void ASomniCoreNPC::ClearRouteWaypoint()
{
	bHasWaypoint = false;
}

void ASomniCoreNPC::ApplyScenarioTuning(float SpeedMultiplier, float EvadeMultiplier, float FleeWander)
{
	if (Steering && BaseMaxSpeed > 0.f)
	{
		Steering->MaxSpeed = BaseMaxSpeed * FMath::Max(SpeedMultiplier, 0.1f);
	}
	EvadeWeightMax = BaseEvadeWeightMax * FMath::Max(EvadeMultiplier, 0.f);
	FleeWanderWeight = FMath::Max(BaseFleeWanderWeight, FleeWander);
}

// ---------------------------------------------------------------------------- Visual

FString ASomniCoreNPC::GetCoreStateName() const
{
	switch (CurrentState)
	{
	case ESomniCoreState::Alerta:	return TEXT("Alerta");
	case ESomniCoreState::Panico:	return TEXT("Pánico");
	default:						return TEXT("Tranquilo");
	}
}

FLinearColor ASomniCoreNPC::GetStateColor() const
{
	switch (CurrentState)
	{
	case ESomniCoreState::Alerta:	return ColorAlerta;
	case ESomniCoreState::Panico:	return ColorPanico;
	default:						return ColorTranquilo;
	}
}

void ASomniCoreNPC::UpdateVisuals(float DeltaSeconds)
{
	// Color del material y de la luz según el estado (con transición suave).
	const FLinearColor TargetColor = GetStateColor();
	CurrentColor = ColorBlendSpeed > 0.f && DeltaSeconds > 0.f
		? FMath::CInterpTo(CurrentColor, TargetColor, DeltaSeconds, ColorBlendSpeed)
		: TargetColor;

	if (DynamicMaterial)
	{
		DynamicMaterial->SetVectorParameterValue(ColorParameterName, CurrentColor);
	}
	if (CoreLight)
	{
		CoreLight->SetLightColor(CurrentColor);
	}

	// Flotación.
	BobTime += DeltaSeconds;
	if (CoreMesh && BobAmplitude > 0.f)
	{
		CoreMesh->SetRelativeLocation(CoreMeshBaseLocation + FVector(0.0, 0.0, FMath::Sin(BobTime * BobSpeed) * BobAmplitude));
	}

	// Giro del cristal: más rápido cuanto más asustado está.
	if (CoreMesh && !FMath::IsNearlyZero(SpinSpeed))
	{
		float SpinFactor = 1.f;
		if (CurrentState == ESomniCoreState::Panico)
		{
			SpinFactor = PanicSpinMultiplier;
		}
		else if (CurrentState == ESomniCoreState::Alerta)
		{
			SpinFactor = 1.f + (PanicSpinMultiplier - 1.f) * 0.5f;
		}
		SpinAngle = FMath::Fmod(SpinAngle + SpinSpeed * SpinFactor * DeltaSeconds, 360.f);
		// El giro es local a la malla: el actor sigue orientándose con el steering.
		CoreMesh->SetRelativeRotation(CoreMeshBaseRotation + FRotator(0.0, SpinAngle, 0.0));
	}
}
