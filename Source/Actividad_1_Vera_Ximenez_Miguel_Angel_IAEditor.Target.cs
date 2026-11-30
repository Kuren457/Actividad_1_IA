// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;
using System.Collections.Generic;

public class Actividad_1_Vera_Ximenez_Miguel_Angel_IAEditorTarget : TargetRules
{
	public Actividad_1_Vera_Ximenez_Miguel_Angel_IAEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;

		ExtraModuleNames.AddRange( new string[] { "Actividad_1_Vera_Ximenez_Miguel_Angel_IA" } );
	}
}
