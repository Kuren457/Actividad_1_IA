// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;
using System.Collections.Generic;

public class Actividad_1_Vera_Ximenez_Miguel_Angel_IATarget : TargetRules
{
	public Actividad_1_Vera_Ximenez_Miguel_Angel_IATarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;

		ExtraModuleNames.AddRange( new string[] { "Actividad_1_Vera_Ximenez_Miguel_Angel_IA" } );
	}
}
