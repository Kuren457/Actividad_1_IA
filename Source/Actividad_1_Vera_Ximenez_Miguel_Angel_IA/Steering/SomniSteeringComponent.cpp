// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Steering/SomniSteeringComponent.h"

#include "SomniTypes.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

using SomniMath::Flat;

USomniSteeringComponent::USomniSteeringComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	// Mismo grupo que el actor y el CharacterMovement para poder encadenar: Actor -> Steering -> CMC.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void USomniSteeringComponent::BeginPlay()
{
	Super::BeginPlay();

	WanderTargetLocal = FVector(WanderRadius, 0.0, 0.0);

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	// Nota: no se añade el Tick del actor como prerrequisito. El CharacterMovement ya obliga al actor a
	// tickear después de él (bTickBeforeOwner), así que se formaría un ciclo. El dueño configura en OnPreSteering.
	if (UCharacterMovementComponent* Movement = Owner->FindComponentByClass<UCharacterMovementComponent>())
	{
		CachedMovement = Movement;
		Movement->MaxWalkSpeed = MaxSpeed;
		Movement->MaxAcceleration = MovementComponentAcceleration;
		Movement->bOrientRotationToMovement = false; // la orientación la controla el steering
		// El CharacterMovement consume el input de este frame (y no del siguiente).
		Movement->PrimaryComponentTick.AddPrerequisite(this, PrimaryComponentTick);
	}
}

void USomniSteeringComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (DeltaTime <= 0.f)
	{
		return;
	}

	CurrentDeltaTime = DeltaTime;
	SyncMovementComponent();

	// El dueño ajusta pesos y objetivos para este frame.
	OnPreSteering.Broadcast(DeltaTime);

	const FVector Force = CalculateSteering();
	ApplySteeringForce(Force, DeltaTime);

	if (bDrawDebug && SomniDebug::IsEnabled())
	{
		DrawDebugSteering();
	}
}

void USomniSteeringComponent::SyncMovementComponent()
{
	UCharacterMovementComponent* Movement = CachedMovement.Get();
	if (!Movement)
	{
		return;
	}

	Movement->MaxWalkSpeed = MaxSpeed;

	if (bSyncWithMovementComponent)
	{
		// Si una colisión frena al pawn, el modelo adopta la velocidad real para no "empujar" contra la pared.
		const FVector Actual = Flat(Movement->Velocity);
		if (Velocity.Size() - Actual.Size() > 0.2 * MaxSpeed)
		{
			Velocity = Actual;
		}
	}
}

// ---------------------------------------------------------------------------- Utilidades

FVector USomniSteeringComponent::GetAgentLocation() const
{
	const AActor* Owner = GetOwner();
	return Owner ? Owner->GetActorLocation() : FVector::ZeroVector;
}

FVector USomniSteeringComponent::GetHeading() const
{
	if (Velocity.SizeSquared2D() > 1.0)
	{
		return Flat(Velocity).GetSafeNormal();
	}

	const AActor* Owner = GetOwner();
	const FVector Forward = Owner ? Flat(Owner->GetActorForwardVector()).GetSafeNormal() : FVector::ForwardVector;
	return Forward.IsNearlyZero() ? FVector::ForwardVector : Forward;
}

FVector USomniSteeringComponent::PredictFuturePosition(const AActor* Other) const
{
	if (!Other)
	{
		return GetAgentLocation();
	}

	const FVector OtherPos = Other->GetActorLocation();
	const FVector OtherVel = Flat(Other->GetVelocity());
	const double Distance = FVector::Dist2D(GetAgentLocation(), OtherPos);

	// T = distancia / (MaxSpeed + velocidad del objetivo), limitada por MaxPredictionTime.
	const double Denominator = MaxSpeed + OtherVel.Size();
	double T = Denominator > UE_KINDA_SMALL_NUMBER ? Distance / Denominator : 0.0;
	T = FMath::Min(T, static_cast<double>(MaxPredictionTime));

	return OtherPos + OtherVel * T;
}

bool USomniSteeringComponent::HasForceBudget(const FVector& RunningTotal) const
{
	return RunningTotal.Size() < MaxForce - UE_KINDA_SMALL_NUMBER;
}

bool USomniSteeringComponent::AccumulateForce(FVector& RunningTotal, const FVector& ForceToAdd) const
{
	const double MagnitudeSoFar = RunningTotal.Size();
	const double Remaining = MaxForce - MagnitudeSoFar;
	if (Remaining <= 0.0)
	{
		return false;
	}

	const double MagnitudeToAdd = ForceToAdd.Size();
	if (MagnitudeToAdd < Remaining)
	{
		RunningTotal += ForceToAdd;
	}
	else
	{
		// Solo cabe una parte: se añade truncada y el presupuesto queda agotado.
		RunningTotal += ForceToAdd.GetSafeNormal() * Remaining;
	}
	return true;
}

// ---------------------------------------------------------------------------- Comportamientos básicos

FVector USomniSteeringComponent::Seek(const FVector& Target) const
{
	const FVector Desired = Flat(Target - GetAgentLocation()).GetSafeNormal() * MaxSpeed;
	return Desired - Velocity;
}

FVector USomniSteeringComponent::Flee(const FVector& Target) const
{
	const FVector Desired = Flat(GetAgentLocation() - Target).GetSafeNormal() * MaxSpeed;
	return Desired - Velocity;
}

FVector USomniSteeringComponent::Arrive(const FVector& Target, float SlowRadius) const
{
	const FVector ToTarget = Flat(Target - GetAgentLocation());
	const double Distance = ToTarget.Size();

	if (Distance < ArriveStopRadius)
	{
		return -Velocity; // ya ha llegado: frenar
	}

	// Fuera del radio de frenado va a MaxSpeed; dentro, la velocidad baja proporcionalmente.
	const double DesiredSpeed = SlowRadius > UE_KINDA_SMALL_NUMBER
		? MaxSpeed * FMath::Min(Distance / SlowRadius, 1.0)
		: MaxSpeed;

	const FVector Desired = ToTarget / Distance * DesiredSpeed;
	return Desired - Velocity;
}

FVector USomniSteeringComponent::Pursuit(AActor* Target)
{
	if (!Target)
	{
		return FVector::ZeroVector;
	}

	LastPredictedPosition = PredictFuturePosition(Target);
	bHasPrediction = true;
	return Seek(LastPredictedPosition);
}

FVector USomniSteeringComponent::Evade(AActor* Threat)
{
	if (!Threat)
	{
		return FVector::ZeroVector;
	}

	LastPredictedPosition = PredictFuturePosition(Threat);
	bHasPrediction = true;
	return Flee(LastPredictedPosition);
}

FVector USomniSteeringComponent::Wander()
{
	// Pequeño desplazamiento aleatorio del punto sobre el círculo, reproyectado al radio.
	const double Jitter = WanderJitter * CurrentDeltaTime;
	WanderTargetLocal += FVector(FMath::FRandRange(-1.0, 1.0) * Jitter, FMath::FRandRange(-1.0, 1.0) * Jitter, 0.0);
	WanderTargetLocal = WanderTargetLocal.GetSafeNormal() * WanderRadius;
	if (WanderTargetLocal.IsNearlyZero())
	{
		WanderTargetLocal = FVector(WanderRadius, 0.0, 0.0);
	}

	// Círculo proyectado WanderDistance por delante del agente, orientado según su rumbo.
	const FVector Heading = GetHeading();
	const FRotator HeadingRotation(0.0, Heading.Rotation().Yaw, 0.0);
	LastWanderCircleCenter = GetAgentLocation() + Heading * WanderDistance;
	LastWanderPoint = LastWanderCircleCenter + HeadingRotation.RotateVector(WanderTargetLocal);

	return Seek(LastWanderPoint);
}

FVector USomniSteeringComponent::ObstacleAvoidance()
{
	Sensors.Reset();

	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return FVector::ZeroVector;
	}

	const FVector Heading = GetHeading();
	const FVector RightDir = Heading.RotateAngleAxis(SideSensorAngle, FVector::UpVector);  // +yaw = derecha en UE
	const FVector LeftDir = Heading.RotateAngleAxis(-SideSensorAngle, FVector::UpVector);

	// Central proporcional a la velocidad; laterales más cortos.
	const double CentralLength = SensorMinLength + Velocity.Size() * SensorLookAheadTime;
	const double SideLength = CentralLength * SideSensorLengthRatio;
	const FVector Start = GetAgentLocation() + FVector(0.0, 0.0, SensorHeightOffset);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SomniObstacleAvoidance), false, Owner);
	if (bIgnorePlayerPawn)
	{
		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			Params.AddIgnoredActor(PlayerPawn);
		}
	}
	for (AActor* Ignored : IgnoredActors)
	{
		if (Ignored)
		{
			Params.AddIgnoredActor(Ignored);
		}
	}

	const FVector Directions[3] = { Heading, RightDir, LeftDir };
	const double Lengths[3] = { CentralLength, SideLength, SideLength };
	const double SensorWeights[3] = { 1.0, SideSensorWeight, SideSensorWeight };

	for (int32 Index = 0; Index < 3; ++Index)
	{
		FSomniSensorReading& Reading = Sensors.AddDefaulted_GetRef();
		Reading.Start = Start;
		Reading.End = Start + Directions[Index] * Lengths[Index];

		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, Reading.Start, Reading.End, SensorChannel, Params) && Hit.bBlockingHit)
		{
			FVector Normal = Flat(Hit.ImpactNormal).GetSafeNormal();
			if (Normal.IsNearlyZero())
			{
				Normal = -Directions[Index];
			}

			Reading.bHit = true;
			Reading.ImpactPoint = Hit.ImpactPoint;
			Reading.ImpactNormal = Normal;
			Reading.Proximity = 1.f - FMath::Clamp(static_cast<float>(Hit.Distance / Lengths[Index]), 0.f, 1.f);
		}
	}

	FVector Force = FVector::ZeroVector;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FSomniSensorReading& Reading = Sensors[Index];
		if (!Reading.bHit)
		{
			continue;
		}

		// Repulsión según la normal del impacto: mayor cuanto más cerca.
		const double Strength = MaxSpeed * AvoidanceStrength * Reading.Proximity * SensorWeights[Index];
		Force += Reading.ImpactNormal * Strength;

		if (Index == 0 && AvoidanceTangentialFactor > 0.f)
		{
			// Componente tangencial para rodear el obstáculo en vez de solo frenar ante él.
			FVector Tangent = FVector::CrossProduct(FVector::UpVector, Reading.ImpactNormal);
			const double Alignment = FVector::DotProduct(Tangent, Heading);

			if (FMath::Abs(Alignment) > 0.1)
			{
				// Rodea por el lado hacia el que ya se inclina el rumbo (y lo recuerda).
				Tangent *= FMath::Sign(Alignment);
				AvoidSideMemory = FVector::DotProduct(Tangent, RightDir) >= FVector::DotProduct(Tangent, LeftDir) ? 1.f : -1.f;
			}
			else
			{
				// Choque frontal: lado con el sensor lateral más libre (o el último usado si están igual).
				const float RightProximity = Sensors[1].bHit ? Sensors[1].Proximity : 0.f;
				const float LeftProximity = Sensors[2].bHit ? Sensors[2].Proximity : 0.f;
				if (!FMath::IsNearlyEqual(RightProximity, LeftProximity, 0.05f))
				{
					AvoidSideMemory = RightProximity < LeftProximity ? 1.f : -1.f;
				}
				const FVector PreferredSide = AvoidSideMemory > 0.f ? RightDir : LeftDir;
				Tangent *= FVector::DotProduct(Tangent, PreferredSide) >= 0.0 ? 1.0 : -1.0;
			}

			Force += Tangent * (MaxSpeed * AvoidanceStrength * AvoidanceTangentialFactor * Reading.Proximity);
		}
	}

	return Flat(Force);
}

// ---------------------------------------------------------------------------- Combinación e integración

FVector USomniSteeringComponent::CalculateSteering()
{
	LastAvoidanceForce = FVector::ZeroVector;
	LastEvadeForce = FVector::ZeroVector;
	LastPursuitForce = FVector::ZeroVector;
	LastArriveForce = FVector::ZeroVector;
	LastWanderForce = FVector::ZeroVector;
	bHasPrediction = false;
	Sensors.Reset();

	// Suma ponderada truncada con prioridad: si el presupuesto (MaxForce) se agota, el resto se descarta.
	FVector Total = FVector::ZeroVector;

	if (ObstacleAvoidanceWeight > 0.f && HasForceBudget(Total))
	{
		LastAvoidanceForce = ObstacleAvoidance() * ObstacleAvoidanceWeight;
		AccumulateForce(Total, LastAvoidanceForce);
	}

	if (EvadeWeight > 0.f && EvadeThreat && HasForceBudget(Total))
	{
		LastEvadeForce = Evade(EvadeThreat) * EvadeWeight;
		AccumulateForce(Total, LastEvadeForce);
	}

	if (PursuitWeight > 0.f && PursuitTarget && HasForceBudget(Total))
	{
		LastPursuitForce = Pursuit(PursuitTarget) * PursuitWeight;
		AccumulateForce(Total, LastPursuitForce);
	}

	if (ArriveWeight > 0.f && bHasArriveTarget && HasForceBudget(Total))
	{
		LastArriveForce = Arrive(ArriveTarget, ArriveSlowRadius) * ArriveWeight;
		AccumulateForce(Total, LastArriveForce);
	}

	if (WanderWeight > 0.f && HasForceBudget(Total))
	{
		LastWanderForce = Wander() * WanderWeight;
		AccumulateForce(Total, LastWanderForce);
	}

	LastTotalForce = Flat(Total);
	return LastTotalForce;
}

void USomniSteeringComponent::ApplySteeringForce(const FVector& Force, float DeltaTime)
{
	if (MaxSpeed <= 0.f || DeltaTime <= 0.f)
	{
		return;
	}

	// Accel = Fuerza / Masa ; Velocity += Accel * dt, limitada a MaxSpeed (todo en XY).
	const FVector Acceleration = Flat(Force) / FMath::Max(Mass, UE_KINDA_SMALL_NUMBER);
	Velocity = Flat(Velocity + Acceleration * DeltaTime).GetClampedToMaxSize(MaxSpeed);

	AActor* Owner = GetOwner();
	if (!bMoveOwner || !Owner)
	{
		return;
	}

	const double Speed = Velocity.Size();
	if (Speed <= UE_KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (APawn* Pawn = Cast<APawn>(Owner))
	{
		Pawn->AddMovementInput(Velocity.GetSafeNormal(), static_cast<float>(Speed / MaxSpeed));
	}
	else
	{
		Owner->AddActorWorldOffset(Velocity * DeltaTime, true);
	}

	// Orientar hacia la velocidad (solo yaw).
	if (Speed > 1.0)
	{
		const FRotator TargetRotation(0.0, Velocity.Rotation().Yaw, 0.0);
		const FRotator NewRotation = RotationInterpSpeed > 0.f
			? FMath::RInterpTo(Owner->GetActorRotation(), TargetRotation, DeltaTime, RotationInterpSpeed)
			: TargetRotation;
		Owner->SetActorRotation(NewRotation);
	}
}

void USomniSteeringComponent::ResetSteering()
{
	Velocity = FVector::ZeroVector;
	WanderTargetLocal = FVector(WanderRadius, 0.0, 0.0);
	LastAvoidanceForce = LastEvadeForce = LastPursuitForce = LastArriveForce = LastWanderForce = LastTotalForce = FVector::ZeroVector;
	bHasPrediction = false;
	Sensors.Reset();

	if (UCharacterMovementComponent* Movement = CachedMovement.Get())
	{
		Movement->StopMovementImmediately();
	}
}

// ---------------------------------------------------------------------------- Depuración

void USomniSteeringComponent::DrawDebugSteering() const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Origin = GetAgentLocation() + FVector(0.0, 0.0, DebugHeightOffset);

	auto DrawArrow = [World, &Origin](const FVector& Vector, float Scale, const FColor& Color, float Thickness)
	{
		const FVector Flattened = Flat(Vector) * Scale;
		if (Flattened.SizeSquared() > 1.0)
		{
			DrawDebugDirectionalArrow(World, Origin, Origin + Flattened, 30.f, Color, false, -1.f, 0, Thickness);
		}
	};

	// Velocidad (verde) y una flecha por fuerza.
	DrawArrow(Velocity, VelocityArrowScale, FColor::Green, 4.f);
	DrawArrow(LastArriveForce, ForceArrowScale, FColor::Blue, 2.5f);
	DrawArrow(LastEvadeForce, ForceArrowScale, FColor::Red, 2.5f);
	DrawArrow(LastAvoidanceForce, ForceArrowScale, FColor::Orange, 2.5f);
	DrawArrow(LastWanderForce, ForceArrowScale, FColor(150, 150, 150), 2.5f);
	DrawArrow(LastPursuitForce, ForceArrowScale, FColor::Purple, 2.5f);

	// Sensores: verde libre, rojo con impacto + punto en el impacto.
	for (const FSomniSensorReading& Reading : Sensors)
	{
		if (Reading.bHit)
		{
			DrawDebugLine(World, Reading.Start, Reading.ImpactPoint, FColor::Red, false, -1.f, 0, 1.5f);
			DrawDebugLine(World, Reading.ImpactPoint, Reading.End, FColor(255, 150, 150), false, -1.f, 0, 0.5f);
			DrawDebugPoint(World, Reading.ImpactPoint, 14.f, FColor::Red, false, -1.f, 0);
		}
		else
		{
			DrawDebugLine(World, Reading.Start, Reading.End, FColor::Green, false, -1.f, 0, 1.5f);
		}
	}

	// Posición predicha de la amenaza/objetivo: esfera magenta + línea desde el agente.
	if (bHasPrediction)
	{
		DrawDebugSphere(World, LastPredictedPosition, 30.f, 12, FColor::Magenta, false, -1.f, 0, 1.5f);
		DrawDebugLine(World, Origin, LastPredictedPosition, FColor::Magenta, false, -1.f, 0, 1.f);
	}

	// Círculo de wander (gris) y su punto objetivo.
	if (!LastWanderForce.IsNearlyZero())
	{
		DrawDebugCircle(World, LastWanderCircleCenter, WanderRadius, 24, FColor(150, 150, 150), false, -1.f, 0, 1.f,
			FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), false);
		DrawDebugPoint(World, LastWanderPoint, 10.f, FColor(200, 200, 200), false, -1.f, 0);
	}
#endif
}
