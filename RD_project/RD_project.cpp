// Fill out your copyright notice in the Description page of Project Settings.

#include "RD_project.h"
#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE( FDefaultGameModuleImpl, RD_project, "RD_project" );

// --- GASP migration: восстановление консольных переменных GameAnimationSample ---
// При миграции GASP потерялась регистрация debug-cvar 'DDcvar.*', а ноды в персонаже/AnimBP/foley/
// traversal читают их → лог засыпало "Failed to find console variable".
// Полный список собран grep'ом по Content (DD[Cc][Vv]ar.*). Регистрируем с дефолтами = текущее
// эффективное состояние (0 / 0.f): поведение не меняется, спам исчезает. BP/AnimBP не трогаем.
// Lookup у cvar регистронезависимый, поэтому DDCVar/DDcvar — одно и то же.
#define RD_GASP_CVAR_INT(VarName, Name) \
	static TAutoConsoleVariable<int32> VarName(TEXT(Name), 0, TEXT("(GASP migration shim)"), ECVF_Default);
#define RD_GASP_CVAR_FLOAT(VarName, Name) \
	static TAutoConsoleVariable<float> VarName(TEXT(Name), 0.f, TEXT("(GASP migration shim)"), ECVF_Default);

// Debug draw
RD_GASP_CVAR_INT(CVarDrawCharacterDebugShapes, "DDcvar.DrawCharacterDebugShapes")
RD_GASP_CVAR_INT(CVarDrawCharacterDebugStates, "DDcvar.DrawCharacterDebugStates")
RD_GASP_CVAR_INT(CVarDrawCharacterDebugGraphs, "DDcvar.DrawCharacterDebugGraphs")
RD_GASP_CVAR_INT(CVarDrawVisLogShapesForFoleySounds, "DDcvar.DrawVisLogShapesForFoleySounds")
RD_GASP_CVAR_FLOAT(CVarTraversalDrawDebugDuration, "DDcvar.Traversal.DrawDebugDuration")
RD_GASP_CVAR_INT(CVarTraversalDrawDebugLevel, "DDcvar.Traversal.DrawDebugLevel")

// Styles / control
RD_GASP_CVAR_INT(CVarCameraStyle, "DDcvar.CameraStyle")
RD_GASP_CVAR_INT(CVarAimStyle, "DDcvar.AimStyle")
RD_GASP_CVAR_INT(CVarStrafeStyle, "DDcvar.StrafeStyle")
RD_GASP_CVAR_INT(CVarControlStyle, "DDcvar.ControlStyle")
RD_GASP_CVAR_INT(CVarAnalogInputStyle, "DDcvar.AnalogInputStyle")
RD_GASP_CVAR_INT(CVarPawnClass, "DDcvar.PawnClass")
RD_GASP_CVAR_INT(CVarVisualOverride, "DDcvar.VisualOverride")
RD_GASP_CVAR_INT(CVarNewGameplayCameraSystem, "DDCVar.NewGameplayCameraSystem.Enable")

// Locomotion / animation
RD_GASP_CVAR_INT(CVarMMDatabaseLOD, "DDcvar.MMDatabaseLOD")
RD_GASP_CVAR_FLOAT(CVarOffsetRootBoneTranslationRadius, "DDcvar.OffsetRootBone.TranslationRadius")
RD_GASP_CVAR_INT(CVarFootPlacementMode, "DDCVar.FootPlacementMode")
RD_GASP_CVAR_INT(CVarThreadSafeAnimationUpdate, "DDCVar.ThreadSafeAnimationUpdate.Enable")
RD_GASP_CVAR_INT(CVarExperimentalStateMachine, "DDCVar.ExperimentalStateMachine.Enable")
RD_GASP_CVAR_INT(CVarLocomotionSetupCMC, "DDCVar.LocomotionSetupCMC")
RD_GASP_CVAR_INT(CVarLocomotionSetupMover, "DDCVar.LocomotionSetupMover")

#undef RD_GASP_CVAR_INT
#undef RD_GASP_CVAR_FLOAT
