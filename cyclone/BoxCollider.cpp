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

    bool BoxCollider::computePush(const Vector3& point, real radius, Vector3& outPush, Vector3& outNormal) const
    {
        Vector3 d = point - getAxis(3);
        real h[3] = { halfSize.x + radius, halfSize.y + radius, halfSize.z + radius };
        real local[3];

        for (int i = 0; i < 3; i++)
        {
            local[i] = d * getAxis(i);
            if (local[i] <= -h[i] || local[i] >= h[i])
                return false;             // outside on this axis
        }

        int axis = 0;
        real best = h[0] - real_abs(local[0]);
        for (int i = 1; i < 3; i++)
        {
            real pen = h[i] - real_abs(local[i]);
            if (pen < best) { best = pen; axis = i; }
        }

        outNormal = getAxis(axis) * (local[axis] >= 0 ? (real)1 : (real)-1);
        outPush = outNormal * best;
        return true;
    }
} // cyclone
