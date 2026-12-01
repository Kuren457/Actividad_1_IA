// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class Actividad_1_Vera_Ximenez_Miguel_Angel_IA : ModuleRules
{
	public Actividad_1_Vera_Ximenez_Miguel_Angel_IA(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// El código está en subcarpetas (Agentes, Steering, Gameplay, Jugador, UI):
		// se incluye como "Carpeta/Archivo.h" desde la raíz del módulo.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		// UMG (HUD de Somnigraph construido en C++)
		PrivateDependencyModuleNames.AddRange(new string[] { "UMG", "Slate", "SlateCore" });
	}
}
