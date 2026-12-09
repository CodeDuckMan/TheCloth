//
// Created by Zeben Brown  on 10/1/25.
//

#include "Collider.h"

#include <iostream>
#include <ostream>

#include "RigidBody.h"
#include "verletParticle.h"

namespace cyclone
{
    void Collider::updateInternals()
    {
        if (body != nullptr)
        {
            transform = body->getTransform() * offset;
        }
    }

    Vector3 Collider::getAxis(int index) const
    {
        return transform.getAxisVector(index);
    }

    RigidBody* Collider::getRigidBody() const
    {
        return body;
    }

    ColliderType Collider::getType()
    {
        return type;
    }

    void Collider::setBody(RigidBody* body)
    {
        this->body = body;
    }

    // Collider.cpp
    bool Collider::resolveParticle(VerletParticle* particle, real radius, real friction, bool applyFriction) const
    {
        Vector3 position = particle->getCurrentPosition();
        Vector3 previousPosition = particle->getPreviousPos();

        Vector3 push, normal;
        if (!computePush(position, radius, push, normal))   // box or sphere decides this
            return false;

        Vector3 velocity = position - previousPosition;
        position += push;

        real vn = velocity * normal;
        Vector3 vNormal = normal * vn;
        Vector3 vTangent = velocity - vNormal;
        if (vn < 0) vNormal = Vector3(0, 0, 0);
        if (applyFriction) vTangent *= (1 - friction);
        velocity = vNormal + vTangent;

        particle->setCurrentPosition(position);
        particle->setPreviousPosition(position - velocity);
        return true;
    }
} // cyclone