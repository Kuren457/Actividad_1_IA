// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Jugador/SomniOverheadCamera.h"

#include "Camera/CameraComponent.h"

ASomniOverheadCamera::ASomniOverheadCamera()
{
	// Mirando hacia abajo; la posición se ajusta en el nivel.
	if (USceneComponent* RootScene = GetRootComponent())
	{
		RootScene->SetRelativeRotation(FRotator(-90.0, 0.0, 0.0));
	}

	if (UCameraComponent* Camera = GetCameraComponent())
	{
		Camera->SetFieldOfView(80.f);
		Camera->SetConstraintAspectRatio(false);
	}
}
