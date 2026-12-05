//
// Created by Zeben Brown  on 10/1/25.
//

#include "BoxCollider.h"

#include <iostream>



namespace cyclone
{
    BoxCollider::BoxCollider(Vector3 halfSize)
    {
        this->halfSize = halfSize;
        this->type = ColliderType::BOX;
    }

    RigidBody* BoxCollider::getRigidBody() const
    {
        return Collider::getRigidBody();
    }

    /*Matrix4& BoxCollider::getTransform() const
    {
        return getRigidBody()->getTransform();
    }*/

    Vector3 BoxCollider::getHalfSize() const
    {
        return halfSize;
    }

    real BoxCollider::sizeAlongAxis(const BoxCollider& box, Vector3 axis) const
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

    bool BoxCollider::axisOverlap(const BoxCollider& boxOne, const BoxCollider& boxTwo, const Vector3& axis, const Vector3& toCenter)
    {
        if (axis.squareMagnitude() < 0.01) return true;

        const real ONE_PROJECT = boxOne.sizeAlongAxis(boxOne, axis);
        const real TWO_PROJECT = boxTwo.sizeAlongAxis(boxTwo, axis);

        const real DISTANCE = real_abs(toCenter * axis);
        auto result = DISTANCE <= ONE_PROJECT + TWO_PROJECT;
        return result;
    }
} // cyclone