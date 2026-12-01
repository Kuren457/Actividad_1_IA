// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Agentes/SomniHunterAI.h"

#include "SomniTypes.h"
#include "Agentes/SomniCoreNPC.h"
#include "Gameplay/SomniGameMode.h"
#include "Steering/SomniSteeringComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASomniHunterAI::ASomniHunterAI()
{
	PrimaryActorTick.bCanEverTick = true;

	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Cápsula de tamaño humano: radio 35, altura total 176.
	GetCapsuleComponent()->InitCapsuleSize(35.f, 88.f);
	GetCapsuleComponent()->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	auto MakePart = [this](const TCHAR* Name, UStaticMesh* PartMesh, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(GetCapsuleComponent());
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetGenerateOverlapEvents(false);
		if (PartMesh)
		{
			Part->SetStaticMesh(PartMesh);
		}
		return Part;
	};

	// Cilindro central (106 de alto) + dos semiesferas de radio 35 = cápsula de 176.
	BodyMesh = MakePart(TEXT("BodyMesh"), CylinderMesh.Object, FVector::ZeroVector, FVector(0.7, 0.7, 1.06));
	TopCapMesh = MakePart(TEXT("TopCapMesh"), SphereMesh.Object, FVector(0.0, 0.0, 53.0), FVector(0.7));
	BottomCapMesh = MakePart(TEXT("BottomCapMesh"), SphereMesh.Object, FVector(0.0, 0.0, -53.0), FVector(0.7));

	// ~10 % más rápido que el Núcleo (520) y con menos fuerza (gira peor).
	Steering = CreateDefaultSubobject<USomniSteeringComponent>(TEXT("Steering"));
	Steering->MaxSpeed = 572.f;
	Steering->MaxForce = 1200.f;
	Steering->Mass = 1.f;
	Steering->ObstacleAvoidanceWeight = 3.f;
	Steering->PursuitWeight = 1.5f;
	Steering->MaxPredictionTime = 1.f;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bRunPhysicsWithNoController = true;
	Movement->MaxWalkSpeed = Steering->MaxSpeed;
	Movement->MaxAcceleration = Steering->MovementComponentAcceleration;
	Movement->BrakingDecelerationWalking = 4000.f;
	Movement->bOrientRotationToMovement = false;
	Movement->bUseControllerDesiredRotation = false;
}

void ASomniHunterAI::BeginPlay()
{
	Super::BeginPlay();

	HomeTransform = GetActorTransform();
	BaseMaxSpeed = Steering->MaxSpeed;
	BaseMaxForce = Steering->MaxForce;

	if (!TargetCore)
	{
		for (TActorIterator<ASomniCoreNPC> It(GetWorld()); It; ++It)
		{
			TargetCore = *It;
			break;
		}
	}

	// Sus sensores no deben esquivar a su propia presa.
	if (TargetCore)
	{
		Steering->IgnoredActors.AddUnique(TargetCore.Get());
	}

	for (UStaticMeshComponent* Part : { BodyMesh.Get(), TopCapMesh.Get(), BottomCapMesh.Get() })
	{
		if (UMaterialInstanceDynamic* Material = Part->CreateDynamicMaterialInstance(0, HunterMaterial))
		{
			Material->SetVectorParameterValue(ColorParameterName, HunterColor);
		}
	}

	bHunting = bStartHunting;
	ApplyHuntingState();
}

void ASomniHunterAI::SetHunting(bool bNewHunting)
{
	if (bHunting == bNewHunting)
	{
		return;
	}

	bHunting = bNewHunting;
	if (bHunting)
	{
		ResetToHome(); // aparece en su punto de inicio...
	}
	ApplyHuntingState();

	// ...o donde diga el escenario de la ronda actual (detrás, por un flanco, emboscado...).
	if (bHunting)
	{
		if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
		{
			GameMode->PlaceHunterForCurrentScenario();
		}
	}

	UE_LOG(LogSomni, Log, TEXT("Cazador %s"), bHunting ? TEXT("activado") : TEXT("desactivado"));
}

void ASomniHunterAI::ApplyHuntingState()
{
	// Inactivo = invisible, sin colisión y sin simular (para que no caiga ni estorbe).
	SetActorHiddenInGame(!bHunting);
	SetActorEnableCollision(bHunting);
	Steering->SetComponentTickEnabled(bHunting);
	GetCharacterMovement()->SetComponentTickEnabled(bHunting);
	Steering->PursuitTarget = bHunting ? TargetCore.Get() : nullptr;

	if (!bHunting)
	{
		Steering->ResetSteering();
	}
}

void ASomniHunterAI::ResetToHome()
{
	SetActorLocationAndRotation(HomeTransform.GetLocation(), HomeTransform.GetRotation(), false, nullptr, ETeleportType::ResetPhysics);
	Steering->ResetSteering();
	PursuitStartTime = 0.f;
}

void ASomniHunterAI::PlaceForRound(const FVector& Location, const FRotator& Rotation, float StartDelay)
{
	SetActorLocationAndRotation(Location, FRotator(0.0, Rotation.Yaw, 0.0), false, nullptr, ETeleportType::ResetPhysics);
	Steering->ResetSteering();

	const UWorld* World = GetWorld();
	PursuitStartTime = World ? World->GetTimeSeconds() + FMath::Max(StartDelay, 0.f) : 0.f;
	Steering->PursuitTarget = bHunting && StartDelay <= 0.f ? TargetCore.Get() : nullptr;
}

void ASomniHunterAI::ApplyScenarioTuning(float SpeedMultiplier, float ForceMultiplier, float PredictionTime)
{
	if (BaseMaxSpeed > 0.f)
	{
		Steering->MaxSpeed = BaseMaxSpeed * FMath::Max(SpeedMultiplier, 0.1f);
	}
	if (BaseMaxForce > 0.f)
	{
		Steering->MaxForce = BaseMaxForce * FMath::Max(ForceMultiplier, 0.1f);
	}
	Steering->MaxPredictionTime = FMath::Max(PredictionTime, 0.f);
}

float ASomniHunterAI::GetRemainingStartDelay() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(PursuitStartTime - World->GetTimeSeconds(), 0.f) : 0.f;
}

void ASomniHunterAI::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bHunting || !TargetCore)
	{
		return;
	}

	// Durante la espera inicial del escenario se queda quieto (solo ObstacleAvoidance, sin Pursuit).
	const bool bWaiting = GetRemainingStartDelay() > 0.f;
	Steering->PursuitTarget = bWaiting ? nullptr : TargetCore.Get();

#if ENABLE_DRAW_DEBUG
	if (SomniDebug::IsEnabled())
	{
		// Radio de captura (morado) en el suelo.
		const FVector Ground = GetActorLocation() - FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 3.0);
		DrawDebugCircle(GetWorld(), Ground, CaptureRadius, 32, FColor::Purple, false, -1.f, 0, 2.f,
			FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), false);
	}
#endif

	// Captura por distancia.
	if (FVector::Dist2D(GetActorLocation(), TargetCore->GetActorLocation()) <= CaptureRadius)
	{
		UE_LOG(LogSomni, Log, TEXT("El Cazador ha atrapado al Núcleo"));
		if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
		{
			GameMode->NotifyCoreCaptured();
		}
		else
		{
			TargetCore->ResetToHome();
			ResetToHome();
		}
	}
}
