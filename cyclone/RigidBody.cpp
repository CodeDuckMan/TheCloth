//
// Created by Zeben Brown  on 9/24/26.
//

#include "RigidBody.h"

namespace cyclone
{
    RigidBody::RigidBody(Vector3 position, Vector3 linearVelocity, Vector3 acceleration, real linearDamping, real angularDamping, real mass)
    {
        mPosition = position;
        mLinearVelocity = linearVelocity;
        mAcceleration = acceleration;
        mLinearDamping = linearDamping;
        mAngularDamping = angularDamping;
        if (mass != 0.0f)
            mMass = 1/mass;
    }

    static void calculateTransformMatrix(Matrix4& transform, const Vector3& position, const Quaternion& orientation)
    {
        transform.data[0] = 1-2*orientation.j * orientation.j - 2*orientation.k * orientation.k;
        transform.data[1] = 2*orientation.i * orientation.j - 2*orientation.r * orientation.k;
        transform.data[2] = 2*orientation.i * orientation.k + 2*orientation.r * orientation.j;
        transform.data[3] = position.x;

        transform.data[4] = 2*orientation.i * orientation.j + 2*orientation.r * orientation.k;
        transform.data[5] = 1-2*orientation.i * orientation.i - 2*orientation.k * orientation.k;
        transform.data[6] = 2*orientation.j * orientation.k - 2*orientation.r * orientation.i;
        transform.data[7] = position.y;

        transform.data[8] = 2*orientation.i * orientation.k - 2*orientation.r * orientation.j;
        transform.data[9] = 2*orientation.j * orientation.k + 2*orientation.r * orientation.i;
        transform.data[10] = 1-2*orientation.i * orientation.i - 2*orientation.j * orientation.j;
        transform.data[11] = position.z;
    }

    static void transformInertiaTensor(Matrix3& inverseInertiaTensorWorld, const Matrix3& inverseInertiaTensorBody, const Matrix4& rotationMatrix)
    {
        real t4 = rotationMatrix.data[0] * inverseInertiaTensorBody.data[0] + rotationMatrix.data[1] * inverseInertiaTensorBody.data[3] + rotationMatrix.data[2] * inverseInertiaTensorBody.data[6];
        real t9 = rotationMatrix.data[0] * inverseInertiaTensorBody.data[1] + rotationMatrix.data[1] * inverseInertiaTensorBody.data[4] + rotationMatrix.data[2] * inverseInertiaTensorBody.data[7];
        real t14 = rotationMatrix.data[0] * inverseInertiaTensorBody.data[2] + rotationMatrix.data[1] * inverseInertiaTensorBody.data[5] + rotationMatrix.data[2] * inverseInertiaTensorBody.data[8];
        real t28 = rotationMatrix.data[4] * inverseInertiaTensorBody.data[0] + rotationMatrix.data[5] * inverseInertiaTensorBody.data[3] + rotationMatrix.data[6] * inverseInertiaTensorBody.data[6];
        real t33 = rotationMatrix.data[4] * inverseInertiaTensorBody.data[1] + rotationMatrix.data[5] * inverseInertiaTensorBody.data[4] + rotationMatrix.data[6] * inverseInertiaTensorBody.data[7];
        real t38 = rotationMatrix.data[4] * inverseInertiaTensorBody.data[2] + rotationMatrix.data[5] * inverseInertiaTensorBody.data[5] + rotationMatrix.data[6] * inverseInertiaTensorBody.data[8];
        real t52 = rotationMatrix.data[8] * inverseInertiaTensorBody.data[0] + rotationMatrix.data[9] * inverseInertiaTensorBody.data[3] + rotationMatrix.data[10] * inverseInertiaTensorBody.data[6];
        real t57 = rotationMatrix.data[8] * inverseInertiaTensorBody.data[1] + rotationMatrix.data[9] * inverseInertiaTensorBody.data[4] + rotationMatrix.data[10] * inverseInertiaTensorBody.data[7];
        real t62 = rotationMatrix.data[8] * inverseInertiaTensorBody.data[2] + rotationMatrix.data[9] * inverseInertiaTensorBody.data[5] + rotationMatrix.data[10] * inverseInertiaTensorBody.data[8];

        inverseInertiaTensorWorld.data[0] = t4*rotationMatrix.data[0] + t9*rotationMatrix.data[1] + t14*rotationMatrix.data[2];
        inverseInertiaTensorWorld.data[1] = t4*rotationMatrix.data[4] + t9*rotationMatrix.data[5] + t14*rotationMatrix.data[6];
        inverseInertiaTensorWorld.data[2] = t4*rotationMatrix.data[8] + t9*rotationMatrix.data[9] + t14*rotationMatrix.data[10];

        inverseInertiaTensorWorld.data[3] = t28*rotationMatrix.data[0] + t33*rotationMatrix.data[1] + t38*rotationMatrix.data[2];
        inverseInertiaTensorWorld.data[4] = t28*rotationMatrix.data[4] + t33*rotationMatrix.data[5] + t38*rotationMatrix.data[6];
        inverseInertiaTensorWorld.data[5] = t28*rotationMatrix.data[8] + t33*rotationMatrix.data[9] + t38*rotationMatrix.data[10];

        inverseInertiaTensorWorld.data[6] = t52*rotationMatrix.data[0] + t57*rotationMatrix.data[1] + t62*rotationMatrix.data[2];
        inverseInertiaTensorWorld.data[7] = t52*rotationMatrix.data[4] + t57*rotationMatrix.data[5] + t62*rotationMatrix.data[6];
        inverseInertiaTensorWorld.data[8] = t52*rotationMatrix.data[8] + t57*rotationMatrix.data[9] + t62*rotationMatrix.data[10];
    }

    void RigidBody::addForceAtPosition(const Vector3& force, const Vector3& point)
    {
        Vector3 distanceFromPoint = point - mPosition;
        mForceAccumulator += force;
        mTorqueAccumulator += distanceFromPoint % force;
    }

    void RigidBody::setInertiaTensor(Matrix3& inverseInertiaTensor)
    {
        this->mInverseInertiaTensor = inverseInertiaTensor;
        this->mInverseInertiaTensor.invert();
    }

    void RigidBody::setTransform(Matrix4& transform)
    {
        this->mTransform = transform;
    }

    void RigidBody::setPosition(const Vector3& position)
    {
        this->mPosition = position;
    }

    void RigidBody::setLinearVelocity(const Vector3& linearVelocity)
    {
        this->mLinearVelocity = linearVelocity;
    }

    void RigidBody::setAngularVelocity(const Vector3& angularVelocity)
    {
        this->mAngularVelocity = angularVelocity;
    }

    void RigidBody::setAcceleration(const Vector3& acceleration)
    {
        this->mAcceleration = acceleration;
    }

    void RigidBody::setCubeInertiaTensor(const Vector3& halfSize, real mass)
    {
        Vector3 squares = halfSize.componentProduct(halfSize);
        mInverseInertiaTensor.setInertiaTensorCoeffs(0.3f * mass * (squares.y + squares.z), 0.3f * mass * (squares.x + squares.z), 0.3f * mass * (squares.x + squares.y));
    }

    void RigidBody::setLinearDamping(real linearDamping)
    {
        this->mLinearDamping = linearDamping;
    }

    void RigidBody::setAngularDamping(real angularDamping)
    {
        this->mAngularDamping = angularDamping;
    }

    void RigidBody::setMass(real mass)
    {
        if (mass != 0.0f)
            mMass = 1 / mass;

        mMass = mass;
    }

    void RigidBody::setOrientation(const Quaternion &orientation)
    {
        mOrientation = orientation;
    }

    Vector3 RigidBody::getAcceleration() const
    {
        return mAcceleration;
    }

    real RigidBody::getInverseMass() const
    {
        //variable is mass but its stored as the inverse mass
        return mMass;
    }

    Vector3 RigidBody::getPosition() const
    {
        return mPosition;
    }

    Vector3 RigidBody::getLinearVelocity() const
    {
        return mLinearVelocity;
    }

    Vector3 RigidBody::getAngularVelocity() const
    {
        return mAngularVelocity;
    }

    Matrix4& RigidBody::getTransform()
    {
        return mTransform;
    }

    void RigidBody::addForce(const Vector3& force)
    {
        mForceAccumulator += force;
    }

    void RigidBody::addTorque(const Vector3& torque)
    {
        mTorqueAccumulator += torque;
    }

    void RigidBody::applyDrag(float deltaTime)
    {
        //drag force equation
        //0.5 * drag coefficient * air density * object velocity * reference area

        //0.5 * 0.47 * 1.29303 * (object velocity)^2 * 0.00143

        Vector3 velocity = getLinearVelocity();
        real speed = velocity.magnitude();
        if (speed < 0.001f) return;

        float c = 0.03f;
        velocity.normalise();
        velocity *= -1;
        Vector3 drag = velocity * (c * speed * speed);
        addVelocity(drag * deltaTime);
    }

    void RigidBody::addVelocity(const Vector3& velocity)
    {
        mLinearVelocity += velocity;
    }

    void RigidBody::addAcceleration(const Vector3& acceleration)
    {
        mAcceleration += acceleration;
    }

    void RigidBody::integrate(real deltaTime)
    {
        mAcceleration += mForceAccumulator * mMass;
        mLinearVelocity += mAcceleration * deltaTime;
        mLinearVelocity *= pow(mLinearDamping, deltaTime);
        mPosition += mLinearVelocity * deltaTime;

        Vector3 angularAcceleration = mInverseInertiaTensorWorld * mTorqueAccumulator;
        mAngularVelocity += angularAcceleration * deltaTime;
        mAngularVelocity *= pow(mAngularDamping, deltaTime);
        mOrientation.addScaledVector(mAngularVelocity, deltaTime);// updates orientation

        calculateDerivedData(); //updates transform
        clearAccumulators();
    }

    void RigidBody::clearAccumulators()
    {
        mForceAccumulator.clear();
        mTorqueAccumulator.clear();
    }

    void RigidBody::calculateDerivedData()
    {
        mOrientation.normalise(); //prevent rotation scaling
        calculateTransformMatrix(this->mTransform, this->mPosition, this->mOrientation);
        transformInertiaTensor(this->mInverseInertiaTensorWorld, this->mInverseInertiaTensor, this->mTransform);
    }

}
