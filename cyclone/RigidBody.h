//
// Created by Zeben Brown  on 9/24/26.
//

#ifndef GPR350_RIGIDBODY_H
#define GPR350_RIGIDBODY_H
#include "core.h"


namespace cyclone {
    class RigidBody {
        Vector3 mPosition;
        Vector3 mAngularVelocity;
        Vector3 mLinearVelocity;
        Vector3 mAcceleration = {0, 9.81, 0};
        real mLinearDamping;
        real mAngularDamping;
        real mMass; //gets set and stored and set as inverse mass
        Vector3 mForceAccumulator;
        Vector3 mTorqueAccumulator;
        Matrix3 mInverseInertiaTensor;
        Matrix3 mInverseInertiaTensorWorld;
        Matrix4 mTransform;
        Quaternion mOrientation;

        void clearAccumulators();

    public:
        RigidBody(Vector3 position, Vector3 linearVelocity, Vector3 acceleration, real linearDamping, real angularDamping, real mass);
        void integrate(real deltaTime);
        void addForce(const Vector3& force);
        void addTorque(const Vector3& torque);
        void addVelocity(const Vector3& velocity);
        void addAcceleration(const Vector3& acceleration);
        void applyDrag(float deltaTime);
        void addForceAtPosition(const Vector3& force, const Vector3& point); // in world space
        void setMass(real mass);
        void setInertiaTensor(Matrix3& inverseInertiaTensor);
        void setTransform(Matrix4& transform);
        Matrix4& getTransform();
        Vector3 getPosition() const;
        Vector3 getLinearVelocity() const;
        Vector3 getAngularVelocity() const;
        Vector3 getAcceleration() const;
        real getInverseMass() const;
        void setPosition(const Vector3& position);
        void setLinearVelocity(const Vector3& linearVelocity);
        void setAngularVelocity(const Vector3& angularVelocity);
        void setAcceleration(const Vector3& acceleration);
        void setCubeInertiaTensor(const Vector3& halfSize, real mass);
        void setLinearDamping(real linearDamping);
        void setAngularDamping(real angularDamping);
        void setOrientation(const Quaternion& orientation);
        void calculateDerivedData();
    };
}


#endif //GPR350_RIGIDBODY_H
