//
// Created by Zeben Brown  on 10/1/25.
//

#ifndef GPR350_SPHERECOLLIDER_H
#define GPR350_SPHERECOLLIDER_H
#include "Collider.h"

namespace cyclone
{
    class SphereCollider : public Collider
    {
        real radius;

        public:
        explicit SphereCollider(real radius);
        SphereCollider(const Vector3& center, real radius);
        SphereCollider(const SphereCollider& one, const SphereCollider& two);
        bool overlap(const SphereCollider* other) const;
        real getRadius() const;
        RigidBody* getRigidBody() const;
        Vector3 getAxis(unsigned int index) const;
        bool computePush(const Vector3& point, real clothRadius, Vector3& outPush, Vector3& outNormal) const override;
    };
} // cyclone

#endif //GPR350_SPHERECOLLIDER_H