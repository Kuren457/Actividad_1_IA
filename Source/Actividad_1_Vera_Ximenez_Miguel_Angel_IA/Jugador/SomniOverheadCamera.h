// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "SomniOverheadCamera.generated.h"

/**
 * Cámara cenital fija sobre el nivel. La tecla C alterna entre esta cámara y la del jugador
 * (SetViewTargetWithBlend). Si el nivel no tiene ninguna, el PlayerController crea una.
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniOverheadCamera : public ACameraActor
{
	GENERATED_BODY()

public:
	ASomniOverheadCamera();
};
