#include <pch.h>
#define GAMEENTITIES_CPP
#include "GameEntities.h"

#include <Scene/Scene.h>

#include <Scene/Components.h>
#include <Game/Components/EntityComponents.h>
#include <Game/Components/ControllerComponents.h>

#include <Components/Path/PathComponent.h>
#include <Collision/Collision.h>
#include <Game/Components/LevelComponents.h>

#include <Scene/EntityCameraController.h>
#include <FreeCameraController.h>

#include <Game/SpriteCollection.h>
#include <Game.h>
#include <Game/GlobalLayers.h>

#include <Math/Math.h>

#include <Game/Level/CollectableChunk.h>

#include <Game/GameSound.h>


//======================
// Entity factories
//======================
static Entity base_drone_create(EntityType& type, Level& level, const glm::vec2& pos, int lvl, void* data)
{
	Scene& scene = level.GetScene();
	EnemyEntityType& typeCasted = *((EnemyEntityType*)&type);

	Entity enemy = scene.CreateEntity("Drone");
	auto& tc = enemy.GetComponent<TransformComponent>();
	tc.UpdateBothPos(pos);
	VisualComponent& vc = enemy.AddComponent<VisualComponent>(typeCasted.spriteId);
	vc.localTransform = { typeCasted.visualScale / -2.0f, 0.0f };
	vc.scale = typeCasted.visualScale;
	if (typeCasted.animSprite.GetFrameUnsafe(0) != -1)
		enemy.AddComponent<AnimateVisualComponent>(Sprites::anim_energycore_drone);

	if (type.entityId == EnemyEntityTypes::Drone_Colourful->entityId)
	{
		vc.colour = Colour::Random();
	}
	enemy.AddComponent<MoveControllerComponent>(typeCasted.speed);
	enemy.AddComponent<PhysicsMovementComponent>();
	enemy.AddComponent<EntityTypeComponent>(type.entityId);
	glm::vec2 collisionSize{ 0.5f };
	enemy.AddComponent<CollisionComponent>(glm::vec3{ collisionSize / -2.0f, 0.0f }, collisionSize, true);
	enemy.AddComponent<HealthComponent>(typeCasted.maxHp);

	auto& cesc = enemy.AddComponent<CoreEnemyStateComponent>();
	cesc.onKillCallback = typeCasted.onKillCallback;
	cesc.lvl = lvl;

	return enemy;
}

static Entity drone_create(EntityType& type, Level& level, const glm::vec2& pos, int lvl, void* data)
{
	Scene& scene = level.GetScene();
	EnemyEntityType& typeCasted = *((EnemyEntityType*)&type);

	Entity enemy = base_drone_create(type, level, pos, lvl, data);

	if (typeCasted.isStraight)
		enemy.AddComponent<FollowPlayerStraightAIComponent>();
	else
		enemy.AddComponent<FollowPlayerAIComponent>();

	return enemy;
}

static Entity group_arrow_drone_create(EntityType& type, Level& level, const glm::vec2& pos, int lvl, void* data)
{
	Scene& scene = level.GetScene();
	GroupEnemyType& typeData = *((GroupEnemyType*)&type);

	if ((typeData.enemyCount & 2) == 0)
		++typeData.enemyCount;

	glm::vec2 targetPos = pos;
	Entity enemy = base_drone_create(type, level, targetPos, lvl, data);
	auto gaac = enemy.AddComponent<GroupArrowAIComponent>();
	gaac.dir = typeData.dir;
	gaac.speed = typeData.speed * 0.8f;
	
	glm::vec2 angleDir = Math::angleToNormalizedVector(typeData.angle);

	for (int i = 0; i < typeData.enemyCount / 2; ++i)
	{
		targetPos = pos + angleDir * typeData.gap * (i + 1.0f);
		enemy = base_drone_create(type, level, targetPos, lvl, data);
		auto gaac = enemy.AddComponent<GroupArrowAIComponent>();
		gaac.dir = typeData.dir;
		gaac.speed = typeData.speed * 0.8f;
	}
	angleDir = Math::angleToNormalizedVector(-typeData.angle);
	for (int i = 0; i < typeData.enemyCount / 2; ++i)
	{
		targetPos = pos + angleDir * typeData.gap * (i + 1.0f);
		enemy = base_drone_create(type, level, targetPos, lvl, data);
		auto gaac = enemy.AddComponent<GroupArrowAIComponent>();
		gaac.dir = typeData.dir;
		gaac.speed = typeData.speed * 0.8f;
	}

	return enemy;
}


void on_drone_killed(Level* level, Entity e)
{
	static std::array<SubTexture*, 2> dronePiecesSubTexture{ Sprites::get(Sprites::particle_drone_broken_1), Sprites::get(Sprites::particle_drone_broken_2) };

	static ParticleTemplate particleTemplate_droneDestroyed = []() {
		ParticleTemplate pt;
		pt.beginColour = glm::vec4(1.0f, 1.0f, 1.0f, 200.0f);
		pt.endColour = glm::vec4(1.0f, 1.0f, 1.0f, -1.0f);
		pt.beginSize = 1.0f;
		pt.endSize = 1.0f;
		pt.life = 1.1f;
		pt.velocity = { 0.0f, 0.0f };
		pt.velocityVariation = { 2.0f, 2.0f };
		pt.rotationRange = { Math::degreesToRad(-100), Math::degreesToRad(100) };
		pt.count = 7;
		pt.subTexturePool = dronePiecesSubTexture;
		pt.renderFlag = RenderFlag::NORMAL;
		pt.colourEasingFunc = Math::EasingFunction::easeInExpo;
		return pt;
		}();

	static ParticleTemplate particleTemplate_droneDestroyedRed = []() {
		ParticleTemplate pt = particleTemplate_droneDestroyed;
		pt.count = 1;
		pt.subTexture = Sprites::get(Sprites::particle_drone_broken_red);
		pt.subTexturePool = {};
		return pt;
		}();


	glm::vec2 pos = e.GetTransformComponent().position;
	ParticleTemplate pt = particleTemplate_droneDestroyed;
	pt.startPos = pos;
	e.getScene()->GetParticleManager().Emit(pt);

	pt = particleTemplate_droneDestroyedRed;
	pt.startPos = pos;
	e.getScene()->GetParticleManager().Emit(pt);

	EntityID entityId = e.GetComponent<EntityTypeComponent>().typeId;

	// Add item
	CollectableType collectableType = EnemyEntityTypes::GetEnemyEntityType(entityId.id)->collectableDrop;
	level->GetCollectableManager().AddCollectable(pos, collectableType);

	level->GetLevelStats().onEnemyKilled(entityId);
}


static Entity item_create(EntityType& type, Level& level, const glm::vec2& pos, int lvl, void* data)
{
	CollectableItem::RenderData itemRenderData = *((CollectableItem::RenderData*)data);
	Entity itemEntity = level.GetScene().CreateEntity("FlyingItem");
	VisualComponent& vc = itemEntity.AddComponent<VisualComponent>(itemRenderData.spriteId);
	vc.scale = itemRenderData.size;
	vc.localTransform = { -(vc.scale / 2.0f), 0.0f };
	vc.colour = itemRenderData.colour;
	glm::vec2 p0 = pos;
	itemEntity.GetTransformComponent().UpdateBothPos(p0);
	BezierPathComponent& bezier = itemEntity.AddComponent<BezierPathComponent>(p0, p0 + glm::vec2{ 0.0f, 1.5f }, level.GetPlayer().GetTransformComponent().position);
	bezier.completionTime = 0.7f;
	bezier.onCompletionCallback = [](Entity e) {
		e.QueueDestroy();
		GlobalLayers::game->GetCurrentLevel()->GetPlayerStats().AddExp(5);
		SoundManager::Play(GameSound::exp_gain);
		};
	itemEntity.AddComponent<ItemAnimationControllerComponent>();
	return itemEntity;
}



//======================
// All enemy list
//======================


void EnemyInitGlobal();

void EntityTypes::InitGlobal()
{
	Player = new EntityType{ EntityCategory::Player, "Player" };
	Fireball = new EntityType{ EntityCategory::PlayerBullet, "Fireball" };

	FlyingCollectedItem = new EntityType{ EntityCategory::FlyingItem, "Flying_Collected_Item" };
	FlyingCollectedItem->onCreateCallback = item_create;
	PlayerHitbox = new EntityType{ EntityCategory::RocketHitbox, "Hitbox" };
	EnemyInitGlobal();
}

void EnemyInitGlobal()
{
	using namespace EnemyEntityTypes;

	Asteroid = new EnemyEntityType{ EntityCategory::Enemy, "Asteroid" };
	Asteroid->maxHp = 1.0f;
	Asteroid->speed = 0.5f;
	Asteroid->collectableDrop = CollectableType::NONE;

	EnemyEntityTypes::Enemy = new EnemyEntityType{ EntityCategory::Enemy, "Enemy" };
	EnemyEntityTypes::Enemy->maxHp = 1.0f;
	EnemyEntityTypes::Enemy->speed = 0.6f;
	EnemyEntityTypes::Enemy->collectableDrop = CollectableType::JEWEL1;

	Drone_Normal = new EnemyEntityType{ EntityCategory::Enemy, "Drone_Normal" };
	Drone_Normal->maxHp = 20.0f;
	Drone_Normal->speed = 2.0f;
	Drone_Normal->collectableDrop = CollectableType::JEWEL1;
	Drone_Normal->spriteId = Sprites::drone_normal;
	Drone_Normal->onKillCallback = on_drone_killed;
	Drone_Normal->onCreateCallback = drone_create;

	Drone_EnergyCore = new EnemyEntityType{ EntityCategory::Enemy, "Drone_EnergyCore" };
	Drone_EnergyCore->maxHp = 20.0f;
	Drone_EnergyCore->speed = 2.0f;
	Drone_EnergyCore->collectableDrop = CollectableType::JEWEL1;
	Drone_EnergyCore->spriteId = Sprites::anim_energycore_drone.GetFrameUnsafe(0);
	Drone_EnergyCore->animSprite = Sprites::anim_energycore_drone;
	Drone_EnergyCore->onKillCallback = on_drone_killed;
	Drone_EnergyCore->onCreateCallback = drone_create;

	Drone_Tank = new EnemyEntityType{ EntityCategory::Enemy, "Drone_Tank" };
	Drone_Tank->maxHp = 40.0f;
	Drone_Tank->speed = 1.0f;
	Drone_Tank->collectableDrop = CollectableType::JEWEL2;
	Drone_Tank->spriteId = Sprites::drone_tank;
	Drone_Tank->onKillCallback = on_drone_killed;
	Drone_Tank->onCreateCallback = drone_create;

	Drone_Colourful = new EnemyEntityType{ EntityCategory::Enemy, "Drone_Colourful" };
	Drone_Colourful->maxHp = 0.1f;
	Drone_Colourful->speed = 3.0f;
	Drone_Colourful->collectableDrop = CollectableType::JEWEL1;
	Drone_Colourful->spriteId = Sprites::drone_normal;
	Drone_Colourful->onKillCallback = on_drone_killed;
	Drone_Colourful->onCreateCallback = drone_create;

	Drone_Mother = new EnemyEntityType{ EntityCategory::Enemy, "Drone_Mother" };
	Drone_Mother->maxHp = 30.0f;
	Drone_Mother->speed = 2.0f;
	Drone_Mother->collectableDrop = CollectableType::JEWEL1;
	Drone_Mother->spriteId = Sprites::drone_mother;
	Drone_Mother->onKillCallback = [](Level* level, Entity e)
		{
			auto& cesc = e.GetComponent<CoreEnemyStateComponent>();
			on_drone_killed(level, e);
			glm::vec2 pos = e.GetTransformComponent().position;
			for (int i = 0; i < 5 + cesc.lvl * 2; ++i)
				Entity e = Drone_Colourful->create(*level, {pos.x, pos.y }, 1, nullptr);
		};
	Drone_Mother->onCreateCallback = drone_create;

	TwoWing_Small = new EnemyEntityType{ EntityCategory::Enemy, "TwoWing_Small" };
	TwoWing_Small->maxHp = 15.0f;
	TwoWing_Small->speed = 3.5f;
	TwoWing_Small->visualScale = { -2.0f, -2.0f };
	TwoWing_Small->collectableDrop = CollectableType::JEWEL1;
	TwoWing_Small->spriteId = Sprites::two_wing;
	TwoWing_Small->isStraight = true;
	TwoWing_Small->onKillCallback = on_drone_killed;
	TwoWing_Small->onCreateCallback = drone_create;

	Diamond_enemy = new EnemyEntityType{ EntityCategory::Enemy, "Diamond_enemy" };
	Diamond_enemy->maxHp = 15.0f;
	Diamond_enemy->speed = 3.5f;
	Diamond_enemy->visualScale = { -2.0f, -2.0f };
	Diamond_enemy->collectableDrop = CollectableType::JEWEL1;
	Diamond_enemy->spriteId = Sprites::diamond_enemy;
	Diamond_enemy->isStraight = true;
	Diamond_enemy->onKillCallback = on_drone_killed;
	Diamond_enemy->onCreateCallback = drone_create;

	Group_Arrow_Drone = new GroupEnemyType { EntityCategory::Enemy, "Diamond_enemy" };
	Group_Arrow_Drone->maxHp = 20.0f;
	Group_Arrow_Drone->speed = 2.0f;
	Group_Arrow_Drone->collectableDrop = CollectableType::JEWEL1;
	Group_Arrow_Drone->spriteId = Sprites::drone_normal;
	Group_Arrow_Drone->onKillCallback = on_drone_killed;
	Group_Arrow_Drone->onCreateCallback = drone_create;

}

EnemyEntityType* EnemyEntityTypes::GetEnemyEntityType(entitytypeid_t id)
{
	return (EnemyEntityType*)(EntityType::GetEntityType(id));
}

EnemyEntityType::EnemyEntityType(EntityCategory category, const std::string& name) : EntityType(category, name)
{
	static auto default_create = [](EntityType&, Level&, const glm::vec2&, int, void*) -> Entity
		{
			ASSERT(false, "No creation method has been placed!")
				return Entity::Null;
		};
	onCreateCallback = default_create;
}

GroupEnemyType::GroupEnemyType(EntityCategory category, const std::string& name) : EnemyEntityType(category, name)
{
}
