// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Gameplay/SomniGoalAltar.h"

#include "SomniTypes.h"
#include "Agentes/SomniCoreNPC.h"
#include "Gameplay/SomniGameMode.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASomniGoalAltar::ASomniGoalAltar()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetRelativeLocation(FVector(0.0, 0.0, 100.0));
	Trigger->InitSphereRadius(160.f);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionObjectType(ECC_WorldDynamic);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->ShapeColor = FColor(120, 255, 200);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(Root);
	BaseMesh->SetRelativeLocation(FVector(0.0, 0.0, 5.0));
	BaseMesh->SetRelativeScale3D(FVector(3.2, 3.2, 0.1));
	BaseMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	if (CylinderMesh.Succeeded())
	{
		BaseMesh->SetStaticMesh(CylinderMesh.Object);
	}

	CrystalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrystalMesh"));
	CrystalMesh->SetupAttachment(Root);
	CrystalMesh->SetRelativeLocation(FVector(0.0, 0.0, 170.0));
	CrystalMesh->SetRelativeRotation(FRotator(45.0, 0.0, 45.0));
	CrystalMesh->SetRelativeScale3D(FVector(0.35));
	CrystalMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	if (CubeMesh.Succeeded())
	{
		CrystalMesh->SetStaticMesh(CubeMesh.Object);
	}

	AltarLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AltarLight"));
	AltarLight->SetupAttachment(Root);
	AltarLight->SetRelativeLocation(FVector(0.0, 0.0, 170.0));
	AltarLight->SetIntensityUnits(ELightUnits::Candelas);
	AltarLight->SetIntensity(40.f);
	AltarLight->SetAttenuationRadius(600.f);
	AltarLight->SetCastShadows(false);
	AltarLight->SetLightColor(AltarColor);
}

void ASomniGoalAltar::BeginPlay()
{
	Super::BeginPlay();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ASomniGoalAltar::OnTriggerBeginOverlap);

	for (UStaticMeshComponent* Mesh : { BaseMesh.Get(), CrystalMesh.Get() })
	{
		if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, AltarMaterial))
		{
			Material->SetVectorParameterValue(ColorParameterName, AltarColor);
		}
	}
	AltarLight->SetLightColor(AltarColor);
}

void ASomniGoalAltar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CrystalMesh && CrystalSpinSpeed != 0.f)
	{
		CrystalMesh->AddLocalRotation(FRotator(0.0, CrystalSpinSpeed * DeltaSeconds, 0.0));
	}
}

void ASomniGoalAltar::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASomniCoreNPC* Core = Cast<ASomniCoreNPC>(OtherActor);
	if (!Core)
	{
		return;
	}

	UE_LOG(LogSomni, Log, TEXT("Recomposición: el Núcleo ha llegado al altar %s"), *GetName());
	if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		GameMode->NotifyCoreReachedAltar();
	}
	else
	{
		Core->ResetToHome();
	}
}
