#ifndef TARGET_GAME_PHYSICS_H
#define TARGET_GAME_PHYSICS_H

#include "common/base/core/e_vec3.h"

class EVec3;

class Physics
{
public:
    static const char* GetGravitateTraceFormat(int index);
    static const char* GetMoveTraceFormat(int index);
    const EVec3& PhysicsGetPos() const { return m_physicsPos; }
    void PhysicsSetPos(const EVec3& v) { m_physicsPos = v; }
    Physics();
    ~Physics();
    void PhysicsSetVelocity(const EVec3& v) { m_physicsVelocity = v; }
    void PhysicsSetAcceleration(const EVec3& v) { m_physicsAcceleration = v; }
    void PhysicsSetDrag(float f) { m_physicsVelocityDrag = f; }

    void PhysicsSetMaxVelocity(float f) { m_physicsVelocityMax = f; }

private:
    EVec3 m_physicsPos;
    EVec3 m_physicsVelocity;
    EVec3 m_physicsAcceleration;
    float m_physicsVelocityDrag;
    float m_physicsVelocityMax;
    float m_physicsAccelerationScale;
};

#endif
