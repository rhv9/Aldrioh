#pragma once

class Scene;

namespace EntitySystem {
	void CoreEntitySystems(Timestep ts, Scene& scene);
	void RotationSystem(Timestep ts, Scene& scene);
	void HealthSystem(Timestep ts, Scene& scene);
	void StatSystem(Timestep ts, Scene& scene);

	void HitboxSystem(Timestep ts, Scene& scene);

	void EntityOutsideScreenSystem(Timestep ts, Scene& scene);
}