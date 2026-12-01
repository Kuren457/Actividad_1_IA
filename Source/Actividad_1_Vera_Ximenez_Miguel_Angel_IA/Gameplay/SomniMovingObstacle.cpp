// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Gameplay/SomniMovingObstacle.h"

#include "SomniTypes.h"

#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ASomniMovingObstacle::ASomniMovingObstacle()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	// Cubo de 200 x 200 x 300 apoyado en el suelo (el origen del actor va en el suelo).
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetRelativeLocation(FVector(0.0, 0.0, 150.0));
	Mesh->SetRelativeScale3D(FVector(2.0, 2.0, 3.0));
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ASomniMovingObstacle::BeginPlay()
{
	Super::BeginPlay();

	StartLocation = GetActorLocation();
	StartRotation = GetActorRotation();
	ElapsedTime = 0.f;
}

void ASomniMovingObstacle::ResetObstacle()
{
	ElapsedTime = 0.f;
	SetActorLocationAndRotation(StartLocation, StartRotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ASomniMovingObstacle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;

	if (Mode == ESomniObstacleMode::Oscilar)
	{
		// Entre los puntos A = Start - Dir*Amp y B = Start + Dir*Amp con un seno.
		const FVector Direction = StartRotation.RotateVector(MoveDirection.GetSafeNormal());
		const float Wave = FMath::Sin(ElapsedTime * OscillationSpeed + PhaseOffset);
		SetActorLocation(StartLocation + Direction * (Amplitude * Wave));
	}
	else
	{
		SetActorRotation(StartRotation + FRotator(0.0, FMath::RadiansToDegrees(PhaseOffset) + RotationSpeed * ElapsedTime, 0.0));
	}

#if ENABLE_DRAW_DEBUG
	if (SomniDebug::IsEnabled() && Mode == ESomniObstacleMode::Oscilar)
	{
		// Recorrido y sus dos puntos extremos.
		const FVector Direction = StartRotation.RotateVector(MoveDirection.GetSafeNormal());
		const FVector PointA = StartLocation - Direction * Amplitude + FVector(0.0, 0.0, 5.0);
		const FVector PointB = StartLocation + Direction * Amplitude + FVector(0.0, 0.0, 5.0);
		DrawDebugLine(GetWorld(), PointA, PointB, FColor(255, 200, 0), false, -1.f, 0, 2.f);
		DrawDebugPoint(GetWorld(), PointA, 16.f, FColor(255, 200, 0), false, -1.f, 0);
		DrawDebugPoint(GetWorld(), PointB, 16.f, FColor(255, 200, 0), false, -1.f, 0);
	}
#endif
}
