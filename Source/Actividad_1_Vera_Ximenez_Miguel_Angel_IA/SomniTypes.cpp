// Somnigraph - Actividad 1 (Steering Behaviors)

#include "SomniTypes.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY(LogSomni);

static TAutoConsoleVariable<bool> CVarSomniDebug(
	TEXT("Somni.Debug"),
	true,
	TEXT("Muestra la visualizacion de depuracion de Somnigraph (circulos, fuerzas, sensores, rastros)."),
	ECVF_Default);

bool SomniDebug::IsEnabled()
{
	return CVarSomniDebug.GetValueOnGameThread();
}

void SomniDebug::SetEnabled(bool bEnabled)
{
	CVarSomniDebug->Set(bEnabled, ECVF_SetByCode);
}
