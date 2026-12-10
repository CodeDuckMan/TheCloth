#pragma once
#include"core.h"
#include <vector>
#include "verletParticle.h"
#include "stick.h"
#include "BoxCollider.h"

namespace cyclone
{
	class Cloth
	{
	public:
		Cloth(real width, real height, real spacing, Vector3 startingPos, real clothMass, bool rotate); // rn num of segments is for both width and height

		void integrate(real dt);


		const std::vector<cyclone::VerletParticle*>& getParticles() const { return m_particles; }
		const std::vector<cyclone::Stick*>& getSticks() const { return m_sticks; }

		const std::vector<cyclone::VerletParticle*>& getAnchorParticles() const { return m_anchorParticles; }
		void particlesPinned(bool particlesPinned);

		void addCollider(Collider* collider);

		void applyWind(const Vector3& wind, real strength, real deltaTime);

	private:
		//box collision
		void resolveCollision(bool applyFriction);
		std::vector<Collider*> m_Colliders;
		real m_CollisionRadius = 0.5f;
		real m_friction = 0.3f;

		std::vector<VerletParticle*> m_particles;
		std::vector<Stick*> m_sticks;

		std::vector<VerletParticle*> m_anchorParticles;

		real m_clothWidth;
		real m_clothHeight;

		Vector3 m_gravity = { 0.0f, -9.8f, 0.0f };

		real m_constraintIterations = 50;

		real m_stickLength;

		bool m_particlesPinned = true;

		int m_cols = 0;
		int m_rows = 0;

	};
}