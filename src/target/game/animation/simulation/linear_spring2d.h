#ifndef TARGET_GAME_ANIMATION_SIMULATION_LINEAR_SPRING2D_H
#define TARGET_GAME_ANIMATION_SIMULATION_LINEAR_SPRING2D_H

#include "common/base/core/e_vec3.h"

class EQuat;
class EVec3;

class LinearSpring2D
{
public:
    static const float DEFAULT_ELASTIC_MODULUS;
    static const float DEFAULT_STIFFNESS_MULTIPLICATION_FACTOR;
    static const float DEFAULT_DRAG_MULTIPLICATION_FACTOR;
    static const float MAX_TIME_STEP;
    static const float MAX_TIME_STEP_INV;

public:
    virtual ~LinearSpring2D() {}
    LinearSpring2D(float length, float area, float mass);
    void Init();
    void CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor);
    void Update(float dt);
    void UpdatePosition(float dt);
    void UpdateAcceleration(float dt);
    void UpdateVelocity(float dt, EVec3& oldAcc);
    void ComputeTipRotationTranslation(float lengthRatio, float areaRatio, EQuat& rot, EVec3& trans, float mulfac);
    EVec3 ComputeRotationAxis();
    void Reset();

private:
    float m_length;
    float m_area;
    float m_mass;
    float m_invmass;
    float m_elasticModulus;
    float m_MOI;
    float m_stiffness;
    float m_viscousDrag;
    EVec3 m_pos;
    EVec3 m_vel;
    EVec3 m_acc;
    EVec3 m_curForce;
};

#endif
