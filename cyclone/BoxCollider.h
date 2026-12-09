//
// Created by Zeben Brown  on 10/1/25.
//

#ifndef GPR350_BOXCOLLIDERS_H
#define GPR350_BOXCOLLIDERS_H
#include "Collider.h"



namespace cyclone
{
    class VerletParticle;
    class RigidBody;

    class BoxCollider : public Collider
    {
        Vector3 halfSize;

        public:
        BoxCollider(Vector3 halfSize);
        RigidBody* getRigidBody() const;
        Matrix4& getTransform() const;
        Vector3 getHalfSize() const;
        Vector3 getAxis(unsigned int index) const;
        real sizeAlongAxis(const BoxCollider& box, Vector3 axis) const;
        static bool axisOverlap(const BoxCollider& boxOne, const BoxCollider& boxTwo, const Vector3& axis, const Vector3& toCenter);
        bool computePush(const Vector3 &point, real radius, Vector3 &outPush, Vector3 &outNormal) const override;

    };
} // cyclone

#endif //GPR350_BOXCOLLIDERS_H