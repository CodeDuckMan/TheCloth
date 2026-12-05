//
// Created by Zeben Brown  on 10/1/25.
//

#include "Collider.h"

#include <iostream>
#include <ostream>

#include "RigidBody.h"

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
} // cyclone