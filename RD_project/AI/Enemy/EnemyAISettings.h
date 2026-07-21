// Fill out your copyright notice in the Description page of Project Settings.

#pragma once



namespace  EnemyAISettings
{
	constexpr float SuspicionThreshold = 0.25f;
	constexpr float InvestigateThreshold = 0.85f;
	constexpr float ChaseThreshold = 0.75f;
	constexpr float SearchThreshold = 0.6f;
	constexpr float LoseTargetThreshold = 0.25f;
	constexpr float FreshNoiseDuration = 5.0f;
	constexpr float ReturnToPatrol = 0.2f;
	
	constexpr float ChaseVisualThreshold = 0.7f;
	
	constexpr float ChaseLoseGrace = 3.0f;
};
