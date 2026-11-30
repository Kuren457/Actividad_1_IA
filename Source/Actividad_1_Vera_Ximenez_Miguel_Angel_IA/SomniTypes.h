// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSomni, Log, All);

/** Interruptor global de la visualización de depuración (tecla G o consola "Somni.Debug 0/1"). */
namespace SomniDebug
{
	bool IsEnabled();
	void SetEnabled(bool bEnabled);
}

namespace SomniMath
{
	/** Proyecta un vector sobre el plano XY (el steering ignora Z). */
	FORCEINLINE FVector Flat(const FVector& V) { return FVector(V.X, V.Y, 0.0); }
}
