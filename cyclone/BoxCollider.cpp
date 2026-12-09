//
// Created by Zeben Brown  on 10/1/25.
//

#include "BoxCollider.h"

#include <iostream>
#include "verletParticle.h"
#include "RigidBody.h"


namespace cyclone
{
    BoxCollider::BoxCollider(Vector3 halfSize)
    {
        this->halfSize = halfSize;
        this->type = ColliderType::BOX;
    }

    RigidBody *BoxCollider::getRigidBody() const
    {
        return Collider::getRigidBody();
    }

    Matrix4& BoxCollider::getTransform() const
    {
        return getRigidBody()->getTransform();
    }

    Vector3 BoxCollider::getHalfSize() const
    {
        return halfSize;
    }

    real BoxCollider::sizeAlongAxis(const BoxCollider &box, Vector3 axis) const
    {
        auto dx = box.getHalfSize().x * abs(axis * box.getAxis(0));
        auto dy = box.getHalfSize().y * abs(axis * box.getAxis(1));
        auto dz = box.getHalfSize().z * abs(axis * box.getAxis(2));
        return dx + dy + dz;
    }

    Vector3 BoxCollider::getAxis(unsigned int index) const
    {
        return Collider::getAxis(index);
    }

    bool BoxCollider::axisOverlap(const BoxCollider &boxOne, const BoxCollider &boxTwo, const Vector3 &axis,
                                  const Vector3 &toCenter)
    {
        if (axis.squareMagnitude() < 0.01) return true;

        const real ONE_PROJECT = boxOne.sizeAlongAxis(boxOne, axis);
        const real TWO_PROJECT = boxTwo.sizeAlongAxis(boxTwo, axis);

        const real DISTANCE = real_abs(toCenter * axis);
        auto result = DISTANCE <= ONE_PROJECT + TWO_PROJECT;
        return result;
    }

    bool BoxCollider::resolveParticle(VerletParticle *particle, real radius, real friction, bool applyFriction)
    {
        Vector3 position = particle->getCurrentPosition();
        Vector3 previousPosition = particle->getPreviousPos();

        Vector3 center = getAxis(3);
        Vector3 distance = position - center;

        real h[3] = {halfSize.x + radius, halfSize.y + radius, halfSize.z + radius};
        real local[3];

        for (int i = 0; i < 3; i++)
        {
            local[i] = distance * getAxis(i);
            if (local[i] <= -h[i] || local[i] >= h[i])
                return false;
        }

        int axis = 0;
        real bestFace = h[0] - real_abs(local[0]);
        for (int i = 1; i < 3; i++)
        {
            real penetration = h[i] - real_abs(local[i]);
            if (penetration < bestFace)
            {
                bestFace = penetration;
                axis = i;
            }
        }

        Vector3 normal = getAxis(axis) * (local[axis] >= 0 ? (real) 1 : (real) -1);

        Vector3 velocity = position - previousPosition;
        position += normal * bestFace;

        //how fast its moving along the normal
        real velocityNormal = velocity * normal;

        //the part of the velocity that points along the normal
        Vector3 vNormal = normal * velocityNormal;

        //slides along the face
        Vector3 vTangent = velocity - vNormal;

        if (velocityNormal < 0)
        {
            vNormal = Vector3(0, 0, 0);
        }

        if (applyFriction)
            vTangent *= (1 - friction);

        velocity = vNormal + vTangent;

        particle->setCurrentPosition(position);
        particle->setPreviousPosition(position - velocity);
        return true;
    }
} // cyclone
