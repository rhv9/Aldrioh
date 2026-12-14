#pragma once

class Scene;

namespace EntitySystem {

	void DumbAISystem(Timestep ts, Scene& scene);
	void EnemyAISystems(Timestep ts, Scene& scene);
}