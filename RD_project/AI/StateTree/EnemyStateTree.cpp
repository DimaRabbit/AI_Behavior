// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyStateTree.h"

UEnemyStateTree::UEnemyStateTree()
{
	TreeSchema = CreateDefaultSubobject<UStateTreeSchema>(TEXT("TreeSchema"));
	
	
}
