#pragma once
#include "IWaveLogic.h"
#include <Game/Entity/GameEntities.h>

struct SpawnerWaveConfig
{
	float cooldownMin = 0.0f, cooldownMax = 1.0f;
	float maxEntities = 5;
	int enemyLevel = 1;
};

class SpawnerWave : public IWaveLogic
{
public:
	SpawnerWave(Level& level, const SpawnerWaveConfig& config, std::vector<EnemyEntityType*> enemyTypes) : IWaveLogic(level), config(config), types(enemyTypes) {}
	virtual ~SpawnerWave() override {}
	virtual void OnCreate() override {}
	virtual void OnUpdate(Timestep ts) override;
	virtual void OnFinish() override {}

	float timer = 0.0f;
	const SpawnerWaveConfig config;
	std::vector<EnemyEntityType*> types;
};