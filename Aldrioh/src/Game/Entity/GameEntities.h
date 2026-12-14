#pragma once
#include "EntityType.h"
#include <Game/Level/CollectableChunk.h>
#include <Scene/Entity.h>
#include <Game/SpriteCollection.h>

#ifdef GAMEENTITIES_CPP
#define GE_GLOBAL_VARIABLE(VAR_NAME) VAR_NAME = nullptr
#define EXTERN_GAMEENTITIES
#else
#define GE_GLOBAL_VARIABLE(VAR_NAME) VAR_NAME
#define EXTERN_GAMEENTITIES extern
#endif

class Level;

struct EnemyEntityType : public EntityType
{
	float maxHp = 1.0f;
	float speed = 1.0f;
	CollectableType collectableDrop = CollectableType::NONE;
	float dmg = 1.0f;
	bool isStraight = false;
	
	spriteid_t spriteId = 0;
	AnimatedSprite animSprite{ -1, 0 };
	glm::vec2 visualScale{ 1.0f };
	void (*onKillCallback)(Level* level, Entity e) = nullptr;

	EnemyEntityType(EntityCategory category, const std::string& name);
};


struct GroupEnemyType : public EnemyEntityType
{
	// Group related
	int enemyCount = 1;
	float gap = 1.0f;
	float angle = 0;
	glm::vec2 dir{ 0 };

	GroupEnemyType(EntityCategory category, const std::string& name);
};

namespace EntityTypes
{
	EXTERN_GAMEENTITIES EntityType* GE_GLOBAL_VARIABLE(Player);
	EXTERN_GAMEENTITIES EntityType* GE_GLOBAL_VARIABLE(Fireball);
	EXTERN_GAMEENTITIES EntityType* GE_GLOBAL_VARIABLE(FlyingCollectedItem);
	EXTERN_GAMEENTITIES EntityType* GE_GLOBAL_VARIABLE(PlayerHitbox);

	void InitGlobal();
}


namespace EnemyEntityTypes {

	EnemyEntityType* GetEnemyEntityType(entitytypeid_t id);

	// Enemy types
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Asteroid);
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Enemy);
	
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Drone_Normal);
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Drone_EnergyCore);
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Drone_Tank);
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Drone_Colourful);
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Drone_Mother);

	
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(TwoWing_Small);
	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Diamond_enemy);

	EXTERN_GAMEENTITIES EnemyEntityType* GE_GLOBAL_VARIABLE(Group_Arrow_Drone);

}