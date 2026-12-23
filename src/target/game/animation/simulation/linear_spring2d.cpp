#include "target/game/animation/simulation/linear_spring2d.h"
#include "common/base/core/e_debug.h"
#include "target/game/animation/simulation/tree_manager.h"
#include "target/game/weather/weather_manager.h"
#include "common/base/core/e_quat.h"
#include <math.h>
#include "common/base/e_standard_macros.h"

const float LinearSpring2D::DEFAULT_ELASTIC_MODULUS = 100000.0f;
const float LinearSpring2D::DEFAULT_STIFFNESS_MULTIPLICATION_FACTOR = 100.0f;
const float LinearSpring2D::DEFAULT_DRAG_MULTIPLICATION_FACTOR = 90.0f;
const float LinearSpring2D::MAX_TIME_STEP = 0.005f;
const float LinearSpring2D::MAX_TIME_STEP_INV = 1.0f / MAX_TIME_STEP;

LinearSpring2D::LinearSpring2D(float length, float area, float mass)
    : m_length(length), m_area(area), m_mass(mass), m_pos(0.0f), m_vel(0.0f), m_acc(0.0f)
{ Init(); }

void LinearSpring2D::Init()
{
    float radiusSq = m_area / PI;
    m_MOI = (PI * (radiusSq * radiusSq)) / 4.0f;
    m_invmass = 1.0f / m_mass;
    m_curForce = EVec3(0.0f);
    CalculateConstants(DEFAULT_ELASTIC_MODULUS, DEFAULT_STIFFNESS_MULTIPLICATION_FACTOR,
                       DEFAULT_DRAG_MULTIPLICATION_FACTOR);
}

void LinearSpring2D::CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor)
{
    m_elasticModulus = fElasticMod;
    m_stiffness = fStiffMulFactor * m_elasticModulus * m_MOI / (m_length * m_length * m_length);
    m_viscousDrag = 1.0f / TWO_PI * (2.0f * fDragMulFactor) * sqrtf(m_stiffness / m_mass);
}

static const unsigned int kMinLinearIterLimit = 20;

void LinearSpring2D::Update(float dt)
{
    unsigned int updateIter = 1;

    m_curForce = (TreeManager::GetManager()->GetWindForceMultiplier() * GetWeatherManager()->GetWindSpeed()) *
                 GetWeatherManager()->GetWindDirection();

    if (dt > MAX_TIME_STEP)
    {
        unsigned int kMaxIter =
            (GetWeatherManager()->GetWindLevel() > Weather::WIND_LEVEL_LIGHT ? GetWeatherManager()->GetWindLevel() :
                                                                               Weather::WIND_LEVEL_LIGHT);
        kMaxIter *= kMaxIter;
        kMaxIter = kMaxIter > kMinLinearIterLimit ? kMaxIter : kMinLinearIterLimit;

        updateIter = MAX_TIME_STEP_INV * dt;
        if (updateIter > kMaxIter)
        {
            updateIter = kMaxIter;
        }

        for (unsigned int i = 0; i < updateIter; i++)
        {
            EVec3 oldAcc(m_acc);
            UpdatePosition(MAX_TIME_STEP);
            UpdateAcceleration(MAX_TIME_STEP);
            UpdateVelocity(MAX_TIME_STEP, oldAcc);
        }
    }
    else
    {
        EVec3 oldAcc(m_acc);
        UpdatePosition(dt);
        UpdateAcceleration(dt);
        UpdateVelocity(dt, oldAcc);
    }
}

void LinearSpring2D::UpdatePosition(float dt) { m_pos += dt * m_vel + 0.5f * dt * dt * m_acc; }

void LinearSpring2D::UpdateAcceleration(float dt)
{ m_acc = m_invmass * ((m_curForce - m_stiffness * m_pos) - m_viscousDrag * (m_vel + 0.5f * dt * m_acc)); }

void LinearSpring2D::UpdateVelocity(float dt, EVec3& oldAcc) { m_vel += 0.5f * dt * (oldAcc + m_acc); }

static const float kMaxDeflectionRatio = 4.0f;
static const float kUnitAxisTolerance = 0.001f;

void LinearSpring2D::ComputeTipRotationTranslation(float lengthRatio,
                                                   float areaRatio,
                                                   EQuat& rot,
                                                   EVec3& trans,
                                                   float mulfac)
{
    float invAreaRatioSq = 1.0f / (areaRatio * areaRatio);
    float ratio = invAreaRatioSq * invAreaRatioSq * (lengthRatio * lengthRatio * lengthRatio);
    ratio = ECLAMP(ratio, 0.0f, kMaxDeflectionRatio);

    trans = ratio * m_pos;
    trans *= -1.0f;

    float totDeflection = trans.Mag();
    float slope = 3.0f * totDeflection / (m_length * lengthRatio);
    float angle = mulfac * atanf(slope);

    EVec3 rotAxis = ComputeRotationAxis();
    // POTENTIAL RETAIL BUG: a spring at rest has no axis, so rot stays uninitialised
    if (fabsf(rotAxis.Mag() - 1.0f) < kUnitAxisTolerance)
    {
        rot = EQuat(rotAxis, angle);
    }

    trans = EVec3(0.0f);
}

EVec3 LinearSpring2D::ComputeRotationAxis()
{
    EVec3 orient(m_pos.x, m_pos.y, 0.0f);
    EVec3 rotAxis(-orient.y, orient.x, 0.0f);
    float normalZVal = rotAxis.x * orient.y - rotAxis.y * orient.x;
    if (normalZVal < 0.0f)
    {
        rotAxis *= -1.0f;
    }

    if (rotAxis.MagSq() < 1.00000005e-20f)
    {
        rotAxis *= 1e20f;
    }

    rotAxis.Normalize();
    return rotAxis;
}

void LinearSpring2D::Reset()
{
    m_pos.Set(0.0f);
    m_vel.Set(0.0f);
    m_acc.Set(0.0f);
}
