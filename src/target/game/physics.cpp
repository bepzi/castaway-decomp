#include "target/game/physics.h"
#include "common/base/stdio/ea_printf.h"

static const float kLandDistance = 0.01f;

bool g_tracePhysics = false;

Physics::Physics() : m_physicsPos(0.0f), m_physicsVelocity(0.0f), m_physicsAcceleration(0.0f)
{
    m_physicsVelocityDrag = 0.0f;
    m_physicsVelocityMax = 0.0f;
    m_physicsAccelerationScale = 0.0f;
}

Physics::~Physics() {}

bool Physics::PhysicsMove(const EVec3& vTarget, float fTime)
{
    Printf("PhysicsMove:\n");

    EVec3 vDrag = m_physicsVelocity * m_physicsVelocityDrag;
    m_physicsVelocity += (m_physicsAcceleration - vDrag) * fTime;
    float fSpeed = m_physicsVelocity.Mag();
    if (fSpeed > m_physicsVelocityMax)
    {
        m_physicsVelocity *= m_physicsVelocityMax / fSpeed;
    }
    Printf("    vel=%f,%f,%f - %f\n", m_physicsVelocity.x, m_physicsVelocity.y, m_physicsVelocity.z, fSpeed);

    EVec3 vNewPos = m_physicsPos + m_physicsVelocity * fTime;
    EVec3 vBefore = vTarget - m_physicsPos;
    EVec3 vAfter = vTarget - vNewPos;
    if (vBefore * vAfter < 0.0f)
    {
        Printf("    overshot, landed\n");
        m_physicsPos = vTarget;
        return true;
    }

    float fDistance = vAfter.Mag();
    if (fDistance < kLandDistance)
    {
        Printf("    close enough %f<%f, landed\n", fDistance, kLandDistance);
        m_physicsPos = vTarget;
        return true;
    }

    m_physicsPos = vNewPos;
    return false;
}

void Physics::PhysicsGravitate(const EVec3& vTarget)
{
    Printf("PhysicsGravitate:\n");

    EVec3 vDelta = vTarget - m_physicsPos;
    float fDistance = vDelta.Mag();
    Printf("  delta=%f,%f,%f - %f\n", vDelta.x, vDelta.y, vDelta.z, fDistance);

    if (fDistance > 0.0f)
    {
        m_physicsAcceleration = vDelta * (m_physicsAccelerationScale / fDistance);
    }
}
