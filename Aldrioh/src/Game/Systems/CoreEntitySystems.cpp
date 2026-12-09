#include <pch.h>
#include "CoreEntitySystems.h"
#include <Systems/HeadersUpdateSystems.h>
#include <Game/Components/EntityComponents.h>

#include <Game.h>

#include <Game/GlobalLayers.h>
#include <Game/Components/LevelComponents.h>

#include <Game/Entity/GameEntities.h>

void EntitySystem::CoreEntitySystems(Timestep ts, Scene& scene)
{
	// Destroy Entity
	{
		auto view = scene.getRegistry().view<DestroyEntityComponent>();

		for (entt::entity e : view)
		{
			Entity entity = scene.WrapEntityHandle(e);

			if (entity.HasComponent<OnDestroyComponent>())
				entity.GetComponent<OnDestroyComponent>().onDeathFunc(entity);

			if (entity.HasComponent<GlobalDumbAIComponent>())
			{
				GlobalDumbAIComponent& aic = entity.GetComponent<GlobalDumbAIComponent>();
				if (aic.enemyManager.IsValid())
				{
					EnemyManagerComponent& emc = aic.enemyManager.GetComponent<EnemyManagerComponent>();
					emc.entityCount--;
				}
			}

			scene.DestroyEntity(entity);
		}
	}

	// Visual Hit System

	{
		auto view = scene.getRegistry().view<CoreEnemyStateComponent, VisualComponent>();
		for (entt::entity e : view)
		{
			auto [cesc, vc] = view.get<CoreEnemyStateComponent, VisualComponent>(e);

			switch (cesc.hitVisualState)
			{
			case HitVisualState::JUST_HIT:
				cesc.hitvisualOriginalColour = vc.colour;
				vc.colour = glm::vec4{ 1 };
				vc.flags = 1;
				cesc.hitVisualState = HitVisualState::COUNTING_DOWN;
				break;
			case HitVisualState::COUNTING_DOWN:
				if (cesc.hitVisualTimer <= 0.0f)
					cesc.hitVisualState = HitVisualState::FINISH;
				cesc.hitVisualTimer -= ts;
				break;
			case HitVisualState::FINISH:
				vc.colour = cesc.hitvisualOriginalColour;
				vc.flags = 0;
				cesc.hitVisualState = HitVisualState::NORMAL;
				break;
			}
		}
	}


}

void EntitySystem::RotationSystem(Timestep ts, Scene& scene)
{
	uint32_t tickCount = Game::Instance().GetTickCount();
	auto view = scene.getRegistry().view<RotationComponent, VisualComponent>();
	for (entt::entity e : view)
	{
		auto [rc, vc] = view.get<RotationComponent, VisualComponent>(e);

		if ((tickCount % rc.skipTicks) == 0)
		{
			if (rc.shouldRotateTo)
				vc.rotation = rc.angle;
			else
				vc.rotation += rc.angle * ts * rc.skipTicks;
		}
	}
}

void EntitySystem::HealthSystem(Timestep ts, Scene& scene)
{
	auto view = scene.getRegistry().view<HealthComponent>();
	Level* level = scene.GetFirstComponent<LevelComponent>().level;
	for (entt::entity e : view)
	{
		Entity entity = scene.WrapEntityHandle(e);
		HealthComponent& hc = view.get<HealthComponent>(e);

		if (hc.health <= 0.0f)
		{
			if (entity.HasComponent<CoreEnemyStateComponent>())
			{
				auto& cesc = entity.GetComponent<CoreEnemyStateComponent>();

				if (cesc.onKillCallback)
					cesc.onKillCallback(level, entity);
			}
			entity.QueueDestroy();
		}
	}
}

void EntitySystem::StatSystem(Timestep ts, Scene& scene)
{
	auto view = scene.getRegistry().view<StatComponent>();

	for (entt::entity e : view)
	{
		Entity entity = scene.WrapEntityHandle(e);
		auto& sc = view.get<StatComponent>(e);

		if (sc.dirty)
		{
			sc.dirty = false;
			
			StatModifier newStat;

			if (entity.HasComponent<ModularShipComponent>())
			{
				auto& msc = entity.GetComponent<ModularShipComponent>();
				newStat += msc.CalculateTotalStatModifier();
			}

			sc.precomputedBonusStat = newStat;

			sc.totalCachedStat = sc.baseStat;
			sc.totalCachedStat += sc.precomputedBonusStat;

			if (entity.HasComponent<MoveControllerComponent>())
			{
				auto& mcc = entity.GetComponent<MoveControllerComponent>();
				mcc.speed = sc.totalCachedStat.CalcAcceleration();
				mcc.maxSpeed = sc.totalCachedStat.CalcMaxSpeed();
				mcc.falloffMultiplier = sc.totalCachedStat.CalcMovementFalloff();
			}

			if (entity.HasComponent<HealthComponent>())
			{
				auto& hc = entity.GetComponent<HealthComponent>();
				float newHealth = sc.totalCachedStat.CalcHealth();
				if (hc.maxHealth < newHealth)
				{
					hc.maxHealth = newHealth;
					hc.health = newHealth;
				}
			}

			if (entity.HasComponent<ModularShipComponent>())
			{
				auto& msc = entity.GetComponent<ModularShipComponent>();
				
				for (int i = 0; i < msc.shipModuleCount; ++i)
				{
					msc.shipModuleItems[i]->RecalculateOnStatChanges(sc.totalCachedStat);
				}

				for (int i = 0; i < msc.uniqueCount; ++i)
				{
					((UniqueItem*)msc.uniqueItems[i].get())->ApplyEffectsToPlayer(entity);
				}
			}

			
		}

	}
}

void EntitySystem::HitboxSystem(Timestep ts, Scene& scene)
{
	auto view = scene.getRegistry().view<HitboxComponent>();

	for (entt::entity entityHandle : view)
	{
		auto& hc = view.get<HitboxComponent>(entityHandle);
		scene.WrapEntityHandle(entityHandle).QueueDestroy();
	}

}

void EntitySystem::EntityOutsideScreenSystem(Timestep ts, Scene& scene)
{
	// Only run every second
	if (Game::Instance().GetTickCount() % Game::Instance().GetTicksTarget() != 0)
		return;

	LevelComponent& lc = scene.GetFirstEntity<LevelComponent>().GetComponent<LevelComponent>();
	BoundingArea deathArea = lc.level->GetDeathArea();
	glm::vec2 bottomLeft = deathArea.bottomLeft;
	glm::vec2 topRight = deathArea.topRight;

	auto view = scene.getRegistry().view<TransformComponent, EntityTypeComponent>();
	for (entt::entity e : view)
	{
		auto [tc, etc] = view.get<TransformComponent, EntityTypeComponent>(e);

		// if outside boundaries
		if (tc.position.x < bottomLeft.x || tc.position.y < bottomLeft.y ||
			tc.position.x > topRight.x || tc.position.y > topRight.y)
		{
			Entity eWrapped = scene.WrapEntityHandle(e);

			if (etc.typeId == EnemyEntityTypes::Asteroid->entityId || etc.typeId.category == EntityCategory::Enemy)
			{
				float chance = Math::Random::normalized();
				if (chance < 0.15f)
				{
					lc.level->GetLevelStats().onEnemyWipedByBorder(etc.typeId);

					if (eWrapped.HasComponent<CoreEnemyStateComponent>())
						eWrapped.GetComponent<CoreEnemyStateComponent>().addScoreOnDeath = false;

					eWrapped.QueueDestroy();
				}
				else
				{
					glm::vec2 newSpawnPos = lc.level->GenerateRandomSpawnCoords();
					eWrapped.GetTransformComponent().UpdateBothPos(newSpawnPos);
				}

			}
			else if (etc.typeId.category == EntityCategory::PlayerBullet)
				eWrapped.QueueDestroy();

		}
	}
}

