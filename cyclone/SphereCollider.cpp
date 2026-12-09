//
// Created by Zeben Brown  on 10/1/25.
//

#include "SphereCollider.h"

#include "RigidBody.h"

namespace cyclone
{
    SphereCollider::SphereCollider(real radius)
    {
        this->radius = radius;
        this->type = ColliderType::SPHERE;
    }

    real SphereCollider::getRadius() const
    {
        return radius;
    }

    RigidBody* SphereCollider::getRigidBody() const
    {
        return Collider::getRigidBody();
    }

    Vector3 SphereCollider::getAxis(unsigned int index) const
    {
        return Collider::getAxis(index);
    }

    bool SphereCollider::overlap(const SphereCollider* other) const
    {
        if (this->getRigidBody() != nullptr && other->getRigidBody() != nullptr)
        {
            real distanceSquared = (this->getRigidBody()->getPosition() - other->getRigidBody()->getPosition()).squareMagnitude();
            return distanceSquared < (radius + other->radius) * (radius + other->radius);
        }
        return false;
    }

    bool SphereCollider::computePush(const Vector3 &point, real clothRadius, Vector3 &outPush, Vector3 &outNormal) const
    {
        Vector3 center = getRigidBody()->getPosition();
        Vector3 d = point - center;
        real r = radius + clothRadius;

        real distSq = d.squareMagnitude();
        if (distSq >= r * r)
            return false;                           // outside

        real dist = real_sqrt(distSq);

        if (dist < 0.0001f)
            outNormal = Vector3(0, 1, 0);
        else
            outNormal = d * (1 / dist);

        outPush = outNormal * (r - dist);
        return true;
    }
} // cyclone