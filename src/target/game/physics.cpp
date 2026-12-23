#include "target/game/physics.h"

Physics::Physics() : m_physicsPos(0.0f), m_physicsVelocity(0.0f), m_physicsAcceleration(0.0f)
{
    m_physicsVelocityDrag = 0.0f;
    m_physicsVelocityMax = 0.0f;
    m_physicsAccelerationScale = 0.0f;
}

Physics::~Physics() {}

const char* Physics::GetMoveTraceFormat(int index)
{
    if (index == 0)
    {
        return "PhysicsMove:\n";
    }
    if (index == 1)
    {
        return "    vel=%f,%f,%f - %f\n";
    }
    if (index == 2)
    {
        return "    overshot, landed\n";
    }
    return "    close enough %f<%f, landed\n";
}

const char* Physics::GetGravitateTraceFormat(int index)
{
    if (index == 0)
    {
        return "PhysicsGravitate:\n";
    }
    return "  delta=%f,%f,%f - %f\n";
}
