#ifndef TARGET_GAME_ANIMATION_SIMULATION_ANGULAR_SPRING_H
#define TARGET_GAME_ANIMATION_SIMULATION_ANGULAR_SPRING_H

#include "common/base/core/e_vec3.h"

class EQuat;
class EVec3;

class AngularSpring
{
public:
    static const float DEFAULT_ELASTIC_MODULUS;
    static const float DEFAULT_STIFFNESS_MULTIPLICATION_FACTOR;
    static const float DEFAULT_DRAG_MULTIPLICATION_FACTOR;
    static const float MAX_TIME_STEP;
    static const float MAX_TIME_STEP_INV;
    static const float GRAVITATIONAL_ACCELERATION;
    static const float MAX_ACCELERATION;
    static const float MAX_VELOCITY;

public:
    virtual ~AngularSpring() {}
    AngularSpring(const EVec3& orient, float mass, float xArea, bool bEnableGravityUpdate);
    void Init();
    void InitRotationalAxis();
    void InitPlaneNormal();
    void CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor);
    void Update(float dt);
    void UpdateAngle(float dt);
    void UpdateAngularAcceleration(float dt);
    void UpdateAngularVelocity(float dt, float oldAngularAcc, float oldtwistAcc);
    void UpdateExternalTorque();
    void ComputeCurrentBranchOrient();
    float ComputeSpringTipAngle(float angle);
    void ComputeTipRotationTranslation(EQuat& rot, EVec3&, float mulfac);
    void Reset();

private:
    EVec3 m_orient;
    EVec3 m_rotAxis;
    EVec3 m_normal;
    EVec3 m_currentNormal;
    EVec3 m_currentOrient;
    float m_xArea;
    float m_elasticMod;
    float m_viscousDrag;
    float m_length;
    float m_mass;
    float m_mMOI;
    float m_invmMOI;
    float m_stiffness;
    float m_rotAngle;
    float m_twistAngle;
    float m_angularVel;
    float m_twistVel;
    float m_angularAcc;
    float m_twistAcc;
    bool m_bEnableGravityUpdate;
    EVec3 m_gravityForce;
    EVec3 m_externForce;
    float m_extTorque;
    float m_twistTorque;
};

#endif
