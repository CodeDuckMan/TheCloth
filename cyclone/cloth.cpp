#include "cloth.h"


cyclone::Cloth::Cloth(real width, real height, real spacing, Vector3 startingPos, real clothMass, bool rotate)
{
    m_stickLength = spacing;

    if (rotate)
    {
        for (int y = 0; y <= height - 1; y++)
        {
            for (int x = 0; x <= width - 1; x++)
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
                    VerletParticle *upPoint = m_particles[x + (y - 1) * (width + 1)];
                    Stick *s = new Stick(p, upPoint, spacing);
                    upPoint->addStick(s, 1);
                    p->addStick(s, 1);
                    m_sticks.push_back(s);
                }

                // the two anchor points (pin sets the isAnchor mem variable to true so it doesn't get updated by forces in integration)
                // if (y == 0 && (x == 0 || x == width) || (x == 0 && (y == 0 || y == height)))
                // {
                //     p->pin();
                // }

                if ((x == 0 || x == width) && (y == 0 || y == height))
                    p->pin();

                m_particles.push_back(p);
            }
        }

        /*auto particleCounter = 0;
        auto rowCounter = 1;
        for (auto* particle : m_particles)
        {
            if (particleCounter < (width * height) / 2)
            {
                particle->setCurrentPosition(particle->getPreviousPos() + Vector3(0, width * height / rowCounter, 0));
            }

            else if (particleCounter == (width * height) / 2)
            {
                particle->setCurrentPosition(particle->getPreviousPos() + Vector3(0, (width * height) / 2, 0));
            }

            else if (particleCounter > (width * height) / 2)
            {
                particle->setCurrentPosition(particle->getPreviousPos() - Vector3(0, (width * height) / rowCounter, 0));
            }

            particleCounter++;

            if (particleCounter == (width * height) / width)
            {
                rowCounter++;
            }
        }*/
    }

    else
    {
        for (int y = 0; y <= height; y++)
        {
            for (int x = 0; x <= width; x++)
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
                    VerletParticle *upPoint = m_particles[x + (y - 1) * (width + 1)];
                    Stick *s = new Stick(p, upPoint, spacing);
                    upPoint->addStick(s, 1);
                    p->addStick(s, 1);
                    m_sticks.push_back(s);
                }

                // the two anchor points (pin sets the isAnchor mem variable to true so it doesn't get updated by forces in integration)
                if (y == 0 && (x == 0 || x == width))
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

        collideWithBoxes(i == m_constraintIterations - 1);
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

void cyclone::Cloth::addCollider(BoxCollider *collider)
{
    m_Colliders.push_back(collider);
}

void cyclone::Cloth::collideWithBoxes(bool applyFriction)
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
