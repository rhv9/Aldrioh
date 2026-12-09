#include <pch.h>
#include "FixedWaveManager.h"
#include <Scene/Entity.h>
#include "Level.h"

#include <Game/Debug/GameDebugState.h>
#include <imgui.h>

FixedWaveManager::FixedWaveManager(Scene& scene, Level& level) : scene(scene), level(level)
{
}

void FixedWaveManager::InitWaveConfig()
{
	SpawnerWaveConfig waveConfig, waveConfig2;
	waveConfig.cooldownMin = 0.3f;
	waveConfig.cooldownMax = 2.3f;
	waveConfig.maxEntities = 100.0f;
	waveConfig.enemyLevel = 1;
	waveQueue.emplace_back("Wave 1", 60,
		std::vector<IWaveLogic*> {
		new SpawnerWave(level, waveConfig, { EnemyEntityTypes::Drone_Normal}),
	});

	waveConfig.cooldownMin = 0.2f;
	waveConfig.cooldownMax = 1.3f;
	waveConfig.maxEntities = 150.0f;
	waveConfig.enemyLevel = 1;
	waveQueue.emplace_back("Wave 2", 60,
		std::vector<IWaveLogic*> {
		new SpawnerWave(level, waveConfig, { EnemyEntityTypes::Drone_Normal, EnemyEntityTypes::Drone_EnergyCore }),
	});

	waveConfig.cooldownMin = 0.2f;
	waveConfig.cooldownMax = 1.9f;
	waveConfig.maxEntities = 150.0f;
	waveConfig.enemyLevel = 2;
	waveQueue.emplace_back("Wave 3", 60,
		std::vector<IWaveLogic*> {
		new SpawnerWave(level, waveConfig, {EnemyEntityTypes::Drone_EnergyCore, EnemyEntityTypes::Drone_Tank, EnemyEntityTypes::Drone_Mother}),
	});

	waveConfig.cooldownMin = 0.15f;
	waveConfig.cooldownMax = 1.1f;
	waveConfig.maxEntities = 200.0f;
	waveConfig.enemyLevel = 2;
	waveQueue.emplace_back("Wave 4", 60,
		std::vector<IWaveLogic*> {
		new SpawnerWave(level, waveConfig, { EnemyEntityTypes::Drone_EnergyCore, EnemyEntityTypes::Drone_Tank, EnemyEntityTypes::Drone_Mother }),
	});

	waveConfig.cooldownMin = 0.15f;
	waveConfig.cooldownMax = 1.1f;
	waveConfig.maxEntities = 200.0f;
	waveConfig.enemyLevel = 3;

	waveConfig2.cooldownMin = 0.9f;
	waveConfig2.cooldownMax = 1.7f;
	waveConfig2.maxEntities = 200.0f;
	waveConfig2.enemyLevel = 3;

	waveQueue.emplace_back("Wave 5", 60,
		std::vector<IWaveLogic*> {
		new SpawnerWave(level, waveConfig, { EnemyEntityTypes::Drone_Colourful }),
		new SpawnerWave(level, waveConfig2, { EnemyEntityTypes::Drone_Mother }),
	});

	waveConfig.cooldownMin = 0.1f;
	waveConfig.cooldownMax = 1.0f;
	waveConfig.maxEntities = 250.0f;
	waveConfig.enemyLevel = 3;
	waveQueue.emplace_back("Wave 6", 60);

	waveConfig.cooldownMin = 0.1f;
	waveConfig.cooldownMax = 1.0f;
	waveConfig.maxEntities = 250.0f;
	waveConfig.enemyLevel = 4;
	waveQueue.emplace_back("Wave 7", 60);

	waveConfig.cooldownMin = 0.1f;
	waveConfig.cooldownMax = 1.0f;
	waveConfig.maxEntities = 250.0f;
	waveConfig.enemyLevel = 4;
	waveQueue.emplace_back("Wave 8", 60);

	waveConfig.cooldownMin = 0.1f;
	waveConfig.cooldownMax = 0.8f;
	waveConfig.maxEntities = 250.0f;
	waveConfig.enemyLevel = 4;
	waveQueue.emplace_back("Wave 9", 60);

	waveConfig.cooldownMin = 0.1f;
	waveConfig.cooldownMax = 1.0f;
	waveConfig.maxEntities = 250.0f;
	waveConfig.enemyLevel = 5;
	waveQueue.emplace_back("Wave 10", 60);
	waveQueue.emplace_back("Wave 11", 60);
	waveQueue.emplace_back("Wave 12", 60);
	waveQueue.emplace_back("Wave 13", 60);
	waveQueue.emplace_back("Wave 14", 60);
	waveQueue.emplace_back("Wave 15", 60);
	waveQueue.emplace_back("Wave 16", 60);
	waveQueue.emplace_back("Wave 17", 60);
	waveQueue.emplace_back("Wave 18", 60);
	waveQueue.emplace_back("Wave 19", 60);
	waveQueue.emplace_back("Wave 20", 60);

	finishTime = waveQueue.front().durationSeconds;
}

void FixedWaveManager::OnUpdate(Timestep ts)
{
	// Debugging
	if (!GameDebugState::level_spawnEntites)
		return;

	if (waveIndex < waveQueue.size())
	{
		// Updating waveIndex
		float levelTime = level.GetElapsedTime();
		if (levelTime >= finishTime)
		{
			waveQueue[waveIndex].OnFinish();
			++waveIndex;
			if (waveIndex >= waveQueue.size())
				return;
			finishTime += waveQueue[waveIndex].durationSeconds;
			waveQueue[waveIndex].OnCreate();
		}
		waveQueue[waveIndex].OnUpdate(ts);
	}
}

void FixedWaveManager::SetWave(int index)
{
	LOG_CRITICAL_IF_RETURN(index < 0 || index >= waveQueue.size(), "Trying to set wave index out of bounds!");

	finishTime = 0;
	for (int i = 0; i < index + 1; ++i)
		finishTime += waveQueue[i].durationSeconds;

	waveIndex = index;
	level.SetElapsedTime(finishTime - waveQueue[index].durationSeconds);
	waveQueue[waveIndex].OnCreate();
}

void FixedWaveManager::OnImGuiDebugging()
{
	ImGui::Checkbox("Spawn Enemies", &GameDebugState::level_spawnEntites);
	for (int i = 0; i < waveQueue.size(); ++i)
	{
		WaveGroup& wave = waveQueue[i];
		ImGui::PushID(i);
		ImGui::PushStyleColor(ImGuiCol_Text, i == waveIndex ? ImVec4{ 1.0f, 1.0f, 0.0f, 1.0f } : ImVec4{ 1.0f, 1.0f, 1.0f, 1.0f });

		if (ImGui::Button("Select"))
		{
			SetWave(i);
		}
		ImGui::SameLine();
		ImGui::Text("%d:%s %.1fs", i, wave.name.c_str(), wave.durationSeconds);
		ImGui::PopStyleColor();
		ImGui::PopID();
	}

}
