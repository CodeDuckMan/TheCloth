//
// Created by Zeben Brown  on 10/1/25.
//

#ifndef GPR350_COLLIDER_H
#define GPR350_COLLIDER_H
#include "core.h"

namespace cyclone
{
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

        //this is what i found to use dynamic_cast for intersection tests in main
        virtual ~Collider() = default;
    };
} // cyclone

#endif //GPR350_COLLIDER_H