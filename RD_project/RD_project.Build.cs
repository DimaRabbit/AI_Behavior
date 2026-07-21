// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class RD_project : ModuleRules
{
    public RD_project(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] { "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "AIModule",
            "UMG",
            "Slate",
            "Niagara",
            "StateTreeModule",
            "GameplayStateTreeModule",
            "NavigationSystem",
            "VoiceChat",
            "OnlineSubsystem",
            "OnlineSubsystemUtils"
            // OnlineSubsystemSteam НЕ нужен прямой зависимостью: он подключается плагином
            // (в .uproject) и работает через общий OnlineSubsystem. Плюс он desktop-only —
            // прямая зависимость ломала сборку под Android (RulesError + нет модуля на Android).
        });

        PrivateDependencyModuleNames.AddRange(new string[] { "GameplayAbilities", 
            "GameplayTags",
            "Paper2D",
            "GameplayTasks" });

        PublicIncludePaths.AddRange(new string[] { "RD_project",
        "RD_project/AI/Enemy",
        "RD_project/AdditionalActors",
        "RD_project/Utils",
        "RD_project/Interfaces",
        "RD_project/AI/StateTree",
        "RD_project/AI/StateTreeEvaluators",
        "RD_project/AI/StateTreeTasks",
        "RD_project/Animation",
        "RD_project/Core",
        "RD_project/Components",
         });



        // Uncomment if you are using Slate UI
        // PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

        // Uncomment if you are using online features
        // PrivateDependencyModuleNames.Add("OnlineSubsystem");

        // To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
    }
}
