#pragma once
#include <Scene/Scene.h>
#include <Scene/Entity.h>

#include <Game/Level/CollectableManager.h>

#include "PlayerStats.h"
#include <Core/Window.h>
#include "FixedWaveManager.h"
#include "LevelStats.h"
#include "Item/ItemPool.h"

struct BoundingArea
{
	glm::vec2 bottomLeft{ 0 };
	glm::vec2 topRight{ 0 };

	float GetWidth() { return topRight.x - bottomLeft.x; }
	float GetHeight() { return topRight.y - bottomLeft.y; }
};

class Level
{
public:
	Level(Scene& scene);
	~Level();

	Level(Level& other) = delete;
	Level& operator=(Level& other) = delete;
	Level(Level&& other) = delete;
	Level& operator=(Level&& other) = delete;

	void OnUpdate(Timestep ts);
	void OnRender(Timestep ts);
	void ImGuiRender(Timestep delta);

	void UpdateLevelArea();
	// Gives the bottom left and top right offset for screen to world position
	const BoundingArea& GetScreenBorderOffset() const { return levelArea; }
	BoundingArea GetScreenBorderOffsetByCamera(const glm::vec2& offset);
	BoundingArea GetDeathArea();
	Timestep GetElapsedTime() const { return levelTimeElapsed; }
	void SetElapsedTime(float seconds) { levelTimeElapsed = seconds; }

	// Algorithm to generate the spawn coords for enemies/asteroids
	glm::vec2 GenerateRandomSpawnCoords();

	Entity GetPlayerCamera() { return playerCamera; }
	Entity GetPlayer() { return playerEntity; }
	Scene& GetScene() { return scene; }

	CollectableManager& GetCollectableManager() { return collectableManager; }
	FixedWaveManager& GetFixedWaveManager() { return fixedWaveManager; }
	LevelStats& GetLevelStats() { return levelStats; }
	PlayerStats& GetPlayerStats() { return playerStats; }
	ItemPool& GetItemPool() { return itemPool; }

	void OnLevelUpEvent(PlayerStatsEventArg& e);

	// debugging related
	void Debug_SetEnableDebugCamera(bool enable);
	void Debug_OnMouseButtonForSpawningEnemies(MouseButtonEventArg& e);

protected:
	Scene& scene;
	BoundingArea levelArea;
	Entity playerCamera, debugCamera;
	Entity playerEntity;

	CollectableManager collectableManager;
	FixedWaveManager fixedWaveManager;
	PlayerStats playerStats;
	LevelStats levelStats;
	ItemPool itemPool;

	EventCallbackID<MouseButtonEventArg> mouseButtonCallbackID;
	EventCallbackID<PlayerStatsEventArg> lvlUpCallbackId;

	float levelTimeElapsed = 0.0f;
	float zoomLevel = 6.75f;
};

