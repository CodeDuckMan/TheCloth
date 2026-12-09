#include "cloth.h"


cyclone::Cloth::Cloth(real width, real height, real spacing, Vector3 startingPos, real clothMass, bool rotate)
{
    m_stickLength = spacing;

    if (rotate)
    {
        const int cols = static_cast<int>(width);
        const int rows = static_cast<int>(height);

        for (int y = 0; y < rows; y++)
        {
            for (int x = 0; x < cols; x++)
            {
                VerletParticle *p = new VerletParticle(clothMass, Vector3{startingPos.x + x * spacing, startingPos.y, startingPos.z + y * spacing});

                if (x != 0)
                {
                    VerletParticle *leftPoint = m_particles[m_particles.size() - 1];
                    Stick *s = new Stick(p, leftPoint, spacing);
                    leftPoint->addStick(s, 0);
                    p->addStick(s, 0);
                    m_sticks.push_back(s);
                }

                if (y != 0)
                {
                    VerletParticle *upPoint = m_particles[x + (y - 1) * cols];
                    Stick *s = new Stick(p, upPoint, spacing);
                    upPoint->addStick(s, 1);
                    p->addStick(s, 1);
                    m_sticks.push_back(s);
                }

                if ((x == 0 || x == cols - 1) && (y == 0 || y == rows - 1))
                    p->pin();

                m_particles.push_back(p);
            }
        }
    }

    else
    {

        const int cols = static_cast<int>(width);
        const int rows = static_cast<int>(height);

        for (int y = 0; y < rows; y++)
        {
            for (int x = 0; x < cols; x++)
            {
                VerletParticle *p = new VerletParticle(clothMass, Vector3{startingPos.x + x * spacing, startingPos.y - y * spacing, startingPos.z});

                if (x != 0)
                {
                    VerletParticle *leftPoint = m_particles[m_particles.size() - 1];
                    Stick *s = new Stick(p, leftPoint, spacing);
                    leftPoint->addStick(s, 0);
                    p->addStick(s, 0);
                    m_sticks.push_back(s);
                }

                if (y != 0)
                {
                    VerletParticle *upPoint = m_particles[x + (y - 1) * cols];
                    Stick *s = new Stick(p, upPoint, spacing);
                    upPoint->addStick(s, 1);
                    p->addStick(s, 1);
                    m_sticks.push_back(s);
                }

                // the two anchor points (pin sets the isAnchor mem variable to true so it doesn't get updated by forces in integration)
                if (y == 0 && (x == 0 || x == cols - 1))
                {
                    p->pin();
                }

                m_particles.push_back(p);
            }
        }
    }
}

void cyclone::Cloth::integrate(real dt)
{
    for (int i = 0; i < m_particles.size(); i++)
    {
        m_particles[i]->integrate(dt);
    }

    for (int i = 0; i < m_constraintIterations; i++)
    {
        for (int i = 0; i < m_sticks.size(); i++)
        {
            m_sticks[i]->distanceConstraint(m_stickLength);
        }

        resolveCollision(i == m_constraintIterations - 1);
    }
}

void cyclone::Cloth::particlesPinned(bool particlesPinned)
{
    if (!particlesPinned)
    {
        for (auto* particle : getParticles())
        {
            if (particle->isAnchor())
                particle->unpin();
        }
    }
}

void cyclone::Cloth::addCollider(Collider *collider)
{
    m_Colliders.push_back(collider);
}

void cyclone::Cloth::resolveCollision(bool applyFriction)
{
    for (auto* particle : m_particles)
    {
        if (particle->isAnchor())
            continue;

        for (auto* box : m_Colliders)
        {
            box->resolveParticle(particle, m_CollisionRadius, m_friction, applyFriction);
        }
    }
}
