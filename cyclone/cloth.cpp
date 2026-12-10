#include "cloth.h"


cyclone::Cloth::Cloth(real width, real height, real spacing, Vector3 startingPos, real clothMass, bool rotate)
{
    m_stickLength = spacing;

    const int cols = static_cast<int>(width);
    const int rows = static_cast<int>(height);

    m_cols = cols;
    m_rows = rows;

    if (rotate)
    {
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
                if ((y == 0 || y == rows - 1) && (x == 0 || x == cols - 1))
                {
                    p->pin();
                    m_anchorParticles.push_back(p);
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

void cyclone::Cloth::applyWind(const Vector3 &wind, real strength, real deltaTime)
{
    auto windOnTriangle = [&](VerletParticle* a, VerletParticle* b, VerletParticle* c)
    {
        Vector3 positionA = a->getCurrentPosition();
        Vector3 positionB = b->getCurrentPosition();
        Vector3 positionC = c->getCurrentPosition();

        real maxEdge = m_stickLength * 1.5f;
        real maxEdgeSquare = maxEdge * maxEdge;

        if ((positionB - positionA).squareMagnitude() > maxEdgeSquare ||
            (positionC - positionA).squareMagnitude() > maxEdgeSquare ||
            (positionC - positionB).squareMagnitude() > maxEdgeSquare)
            return;

        Vector3 normal = (positionB - positionA) % (positionC -positionA);
        real length = normal.magnitude();
        if (length < 0.00001) return;

        Vector3 unitNormal = normal * (1 / length);
        real area = length * 0.5f;

        Vector3 velocityA = (positionA - a->getPreviousPos()) * (1 / deltaTime);
        Vector3 velocityB = (positionB - b->getPreviousPos()) * (1 / deltaTime);
        Vector3 velocityC = (positionC - c->getPreviousPos()) * (1 / deltaTime);

        Vector3 triangleVelocity = (velocityA + velocityB + velocityC) * (1.0f / 3.0f);

        Vector3 relativeWind = wind - triangleVelocity;

        Vector3 force = unitNormal * ((unitNormal * relativeWind) * area * strength);

        Vector3 share = force * (1.0f / 3.0f);
        a->addForce(share);
        b->addForce(share);
        c->addForce(share);
    };

    for (int y = 0; y < m_rows - 1; y++)
    {
        for (int x = 0; x < m_cols - 1; x++)
        {
            VerletParticle* particleA = m_particles[x + y * m_cols];
            VerletParticle* particleB = m_particles[(x + 1) + y * m_cols];
            VerletParticle* particleC = m_particles[x + (y + 1) * m_cols];
            VerletParticle* particleD = m_particles[(x + 1) + (y + 1) * m_cols];

            windOnTriangle(particleA, particleC, particleB);
            windOnTriangle(particleB, particleC, particleD);
        }
    }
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
