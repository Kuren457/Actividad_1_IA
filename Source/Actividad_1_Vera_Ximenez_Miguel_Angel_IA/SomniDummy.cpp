// Fill out your copyright notice in the Description page of Project Settings.


#include "SomniDummy.h"

// Sets default values
ASomniDummy::ASomniDummy()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ASomniDummy::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ASomniDummy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

