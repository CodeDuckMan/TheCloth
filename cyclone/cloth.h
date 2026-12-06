#pragma once
#include"core.h"
#include <vector>
#include "verletParticle.h"
#include "stick.h"

namespace cyclone
{
	class Cloth
	{
	public:
		Cloth(real width, real height, real spacing, Vector3 startingPos, real clothMass); // rn num of segments is for both width and height

		void integrate(real dt);
		void setAnchorPoint(int pointX, int pointY, bool isAnchor);

		const std::vector<cyclone::VerletParticle*>& getParticles() const { return m_particles; }
		const std::vector<cyclone::Stick*>& getSticks() const { return m_sticks; }


	private:


		std::vector<std::vector<VerletParticle*>> mTestParticles;

		std::vector<VerletParticle*> m_particles;
		std::vector<Stick*> m_sticks;

		real m_clothWidth;
		real m_clothHeight;

		Vector3 m_gravity = { 0.0f, -9.8f, 0.0f };

		real m_constraintIterations = 50;

		real m_stickLength;

	};
}