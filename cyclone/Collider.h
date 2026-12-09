//
// Created by Zeben Brown  on 10/1/25.
//

#ifndef GPR350_COLLIDER_H
#define GPR350_COLLIDER_H
#include "core.h"

namespace cyclone
{
    class VerletParticle;
    class RigidBody;

    enum class ColliderType
    {
        SPHERE,
        PLANE,
        BOX
    };

    class Collider
    {
        RigidBody* body = nullptr;

        Matrix4 offset;
        Matrix4 transform;
        int overlapCount = 0;

    protected:
        Vector3 getAxis(int index) const;
        ColliderType type;

    public:
        ColliderType getType();
        RigidBody* getRigidBody() const;
        void setBody(RigidBody* body);
        void updateInternals();
        bool resolveParticle(VerletParticle* particle, real radius, real friction, bool applyFriction) const;
        virtual bool computePush(const Vector3& point, real radius, Vector3& outPush, Vector3& outNormal) const = 0;
        void resolveStick(VerletParticle* particleA, VerletParticle* particleB, real radius) const;

        //this is what i found to use dynamic_cast for intersection tests in main
        virtual ~Collider() = default;
    };
} // cyclone

#endif //GPR350_COLLIDER_H