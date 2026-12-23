#include "target/game/animation/simulation/angular_spring.h"
#include "common/base/core/e_debug.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/animation/simulation/tree_branch_manager.h"
#include "common/engine/effects/effectsfunctions.h"
#include "common/base/e_standard_macros.h"
#include <math.h>

const float AngularSpring::DEFAULT_ELASTIC_MODULUS = 1250.0f;
const float AngularSpring::DEFAULT_STIFFNESS_MULTIPLICATION_FACTOR = 5.0f;
const float AngularSpring::DEFAULT_DRAG_MULTIPLICATION_FACTOR = 0.5f;
const float AngularSpring::MAX_TIME_STEP = 0.0075f;
const float AngularSpring::MAX_TIME_STEP_INV = 1.0f / MAX_TIME_STEP;
const float AngularSpring::GRAVITATIONAL_ACCELERATION = -10.0f;
const float AngularSpring::MAX_ACCELERATION = 4000.0f * PI;
const float AngularSpring::MAX_VELOCITY = 4000.0f * PI;

static const float kTwistStiffnessFactor = 4.0f;

AngularSpring::AngularSpring(const EVec3& orient, float mass, float xArea, bool bEnableGravityUpdate)
    : m_orient(orient)
    , m_xArea(xArea)
    , m_mass(mass)
    , m_twistAngle(0.0f)
    , m_twistVel(0.0f)
    , m_twistAcc(0.0f)
    , m_bEnableGravityUpdate(bEnableGravityUpdate)
    , m_gravityForce(0.0f)
    , m_externForce(0.0f)
    , m_extTorque(0.0f)
    , m_twistTorque(0.0f)
{
    m_length = m_orient.Mag();
    m_orient.Normalize();
    Init();
}

void AngularSpring::Init()
{
    m_rotAngle = 0.0f;
    m_angularVel = 0.0f;
    m_angularAcc = 0.0f;
    m_currentNormal = EVec3(0.0f);
    m_externForce = EVec3(0.0f);

    m_mMOI = m_mass * (m_length * m_length) / 3.0f;
    m_invmMOI = 1.0f / m_mMOI;

    m_orient.Normalize();
    InitRotationalAxis();
    InitPlaneNormal();

    CalculateConstants(DEFAULT_ELASTIC_MODULUS, DEFAULT_STIFFNESS_MULTIPLICATION_FACTOR,
                       DEFAULT_DRAG_MULTIPLICATION_FACTOR);
}

void AngularSpring::InitRotationalAxis()
{
    m_rotAxis = EVec3(-m_orient.y, m_orient.x, 0.0f);
    m_rotAxis.Normalize();
}

void AngularSpring::InitPlaneNormal()
{
    m_normal = m_orient / m_rotAxis;
    m_normal.Normalize();
}

void AngularSpring::CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor)
{
    m_elasticMod = fElasticMod;
    float radiusSq = m_xArea / PI;
    float fMOI = PI * (radiusSq * radiusSq) / 4.0f;
    m_stiffness = fStiffMulFactor * m_elasticMod * fMOI / (m_length * m_length);
    m_viscousDrag = 1.0f / TWO_PI * (2.0f * fDragMulFactor) * sqrtf(m_stiffness / m_mass);
}

static const float kMaxAngularUpdateTime = 0.1f;
static const float kAngularUpdateTimeDivisor = 4.444445f;
static const float kGravityForceStep = 0.1f;
#if defined(EA_PLATFORM_REVOLUTION)
static const unsigned int kMinAngularIterLimit = 4;
#else
static const unsigned int kMinAngularIterLimit = 1;
#endif

void AngularSpring::Update(float dt)
{
    TreeBranchManager* pTreeBranchManager = TreeBranchManager::GetManager();
    if (m_bEnableGravityUpdate)
    {
        if (m_gravityForce.z > GRAVITATIONAL_ACCELERATION)
        {
            m_gravityForce.z -= kGravityForceStep;
        }
        else
        {
            m_bEnableGravityUpdate = false;
        }
    }

    m_externForce = (pTreeBranchManager->GetWindForceMultiplier() * GetWeatherManager()->GetWindSpeed()) *
                    GetWeatherManager()->GetWindDirection();

    unsigned int updateIter = 1;

    if (dt > kMaxAngularUpdateTime)
    {
        dt = kMaxAngularUpdateTime;
    }
    dt /= kAngularUpdateTimeDivisor;

    if (dt > MAX_TIME_STEP)
    {
        unsigned int kMaxIter =
            (GetWeatherManager()->GetWindLevel() > Weather::WIND_LEVEL_LIGHT ? GetWeatherManager()->GetWindLevel() :
                                                                               Weather::WIND_LEVEL_LIGHT);
        kMaxIter *= kMaxIter;
        kMaxIter = kMaxIter > kMinAngularIterLimit ? kMaxIter : kMinAngularIterLimit;

        updateIter = MAX_TIME_STEP_INV * dt;
        if (updateIter > kMaxIter)
        {
            updateIter = kMaxIter;
        }

        for (unsigned int i = 0; i < updateIter; i++)
        {
            float oldAngularAcc = m_angularAcc;
            float oldtwistAcc = m_twistAcc;

            UpdateAngle(MAX_TIME_STEP);
            UpdateAngularAcceleration(MAX_TIME_STEP);
            UpdateAngularVelocity(MAX_TIME_STEP, oldAngularAcc, oldtwistAcc);
        }
    }
    else
    {
        float oldAngularAcc = m_angularAcc;
        float oldtwistAcc = m_twistAcc;

        UpdateAngle(dt);
        UpdateAngularAcceleration(dt);
        UpdateAngularVelocity(dt, oldAngularAcc, oldtwistAcc);
    }
}

void AngularSpring::UpdateAngle(float dt)
{
    m_rotAngle += dt * m_angularVel + 0.5f * dt * dt * m_angularAcc;
    m_twistAngle += dt * m_twistVel + 0.5f * dt * dt * m_twistAcc;
}

void AngularSpring::UpdateAngularAcceleration(float dt)
{
    Weather::WindLevel windLevel = GetWeatherManager()->GetWindLevel();
    m_gravityForce.z += (2.0f * Effects::Rand2f() - 1.0f) * (float)windLevel;
    m_gravityForce.z = ECLAMP(m_gravityForce.z, GRAVITATIONAL_ACCELERATION - (float)windLevel,
                              GRAVITATIONAL_ACCELERATION + (float)windLevel);

    UpdateExternalTorque();

    if (m_angularAcc > 200.0f * PI)
    {
        m_angularAcc =
            m_invmMOI *
            ((m_extTorque - m_stiffness * m_rotAngle) -
             4.0f * m_viscousDrag *
                 ((m_angularVel >= 0.0f ? 1.0f : -1.0f) * fastsqrtf(EABS(m_angularVel)) + 0.5f * dt * m_angularAcc));

        m_twistAcc = m_invmMOI *
                     ((m_twistTorque - kTwistStiffnessFactor * m_stiffness * m_twistAngle) -
                      4.0f * m_viscousDrag *
                          ((m_twistVel >= 0.0f ? 1.0f : -1.0f) * fastsqrtf(EABS(m_twistVel)) + 0.5f * dt * m_twistAcc));
    }
    else if (m_angularAcc > PI)
    {
        m_angularAcc =
            m_invmMOI * ((m_extTorque - m_stiffness * m_rotAngle) -
                         m_viscousDrag * ((m_angularVel >= 0.0f ? 1.0f : -1.0f) * m_angularVel * m_angularVel +
                                          0.5f * dt * m_angularAcc));

        m_twistAcc =
            m_invmMOI *
            ((m_twistTorque - kTwistStiffnessFactor * m_stiffness * m_twistAngle) -
             m_viscousDrag * ((m_twistVel >= 0.0f ? 1.0f : -1.0f) * m_twistVel * m_twistVel + 0.5f * dt * m_twistAcc));
    }
    else
    {
        m_angularAcc = m_invmMOI * ((m_extTorque - m_stiffness * m_rotAngle) -
                                    m_viscousDrag * (m_angularVel + 0.5f * dt * m_angularAcc));

        m_twistAcc = m_invmMOI * ((m_twistTorque - kTwistStiffnessFactor * m_stiffness * m_twistAngle) -
                                  m_viscousDrag * (m_twistVel + 0.5f * dt * m_twistAcc));
    }

    m_angularAcc = ECLAMP(m_angularAcc, -MAX_ACCELERATION, MAX_ACCELERATION);
    m_twistAcc = ECLAMP(m_twistAcc, -MAX_ACCELERATION, MAX_ACCELERATION);
}

void AngularSpring::UpdateAngularVelocity(float dt, float oldAngularAcc, float oldtwistAcc)
{
    m_angularVel += 0.5f * dt * (oldAngularAcc + m_angularAcc);
    m_twistVel += 0.5f * dt * (oldtwistAcc + m_twistAcc);

    m_angularVel = ECLAMP(m_angularVel, -MAX_VELOCITY, MAX_VELOCITY);
    m_twistVel = ECLAMP(m_twistVel, -MAX_VELOCITY, MAX_VELOCITY);
}

void AngularSpring::UpdateExternalTorque()
{
    EVec3 force = m_gravityForce + m_externForce;
    ComputeCurrentBranchOrient();

    EVec3 torque = m_currentOrient / force;
    float torqueMagnitude = torque * m_rotAxis;
    m_twistTorque = torque.z;
    m_extTorque = torqueMagnitude * m_length;
}

void AngularSpring::ComputeCurrentBranchOrient()
{
    EQuat orientAxis(m_orient.x, m_orient.y, m_orient.z, 0.0f);
    EQuat rotQ(m_rotAxis, -m_rotAngle);
    EQuat rotatedOrientAxis = rotQ * orientAxis * rotQ.GetInvert();

    m_currentOrient = EVec3(rotatedOrientAxis.x, rotatedOrientAxis.y, rotatedOrientAxis.z);
    m_currentOrient.Normalize();
}

float AngularSpring::ComputeSpringTipAngle(float angle)
{
    float tipangle = ANGLE_DTOR(180.0f) - acosf((1.0f - 2.0f * cosf(angle)) / sqrtf(5.0f - 4.0f * cosf(angle)));
    return (angle >= 0.0f ? 1.0f : -1.0f) * EABS(tipangle);
}

void AngularSpring::ComputeTipRotationTranslation(EQuat& rot, EVec3&, float mulfac)
{
    float tipangle = mulfac * ComputeSpringTipAngle(m_rotAngle);
    float twistangle = mulfac * ComputeSpringTipAngle(m_twistAngle);
    rot.Set(-twistangle, -tipangle, twistangle);
}

void AngularSpring::Reset()
{
    m_rotAngle = 0.0f;
    m_twistAngle = 0.0f;
    m_angularVel = 0.0f;
    m_twistVel = 0.0f;
    m_angularAcc = 0.0f;
    m_twistAcc = 0.0f;
    m_bEnableGravityUpdate = true;
}
