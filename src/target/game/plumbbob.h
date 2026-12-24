#ifndef TARGET_GAME_PLUMBBOB_H
#define TARGET_GAME_PLUMBBOB_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/bitflags.h"
#include "common/engine/graphics/e_lights.h"
#include "common/engine/core/e_ordertabledata.h"
#include "target/game/physics.h"
#include "target/game/plumbbobmodel.h"

struct ELevelDrawData;
class EOrderTableData;
class ERC;
class EVec2;
class EVec3;
class PlumbBobModel;
class PlumbBobOwner;
class PlumbBobParms;

enum PlumbBob_EffectState
{
    PLUMB_BOB_EFFECT_NONE = 0,
    PLUMB_BOB_EFFECT_POP = 1,

    PLUMB_BOB_EFFECT_MAX
};

enum PlumbBob_MorphState
{
    PLUMB_BOB_MORPHTARGET_PLUMBBOB = 0,
    PLUMB_BOB_MORPHTARGET_ARROW = 1,
    PLUMB_BOB_MORPHTARGET_REPSTAR = 2,
    PLUMB_BOB_MORPHTARGET_REPSTAR_BROKEN = 3,

    PLUMB_BOB_MORPHTARGET_MAX
};

class PlumbBobStackEntry
{
public:
    PlumbBobStackEntry() { m_pOwner = NULL; }

    ~PlumbBobStackEntry() {}

    friend class PlumbBobStack;

private:
    EVec3 m_targetPos;
    PlumbBobOwner* m_pOwner;
};

class PlumbBobStack
{
public:
    static const int kMaxStackDepth = 4;

    void Push(const EVec3& targetPos, PlumbBobOwner* pOwner);
    void Pop(EVec3& targetPos, PlumbBobOwner*& pOwner);
    void Reset();
    PlumbBobStack() : m_stackDepth(0) {}

    ~PlumbBobStack() {}

private:
    int m_stackDepth;
    PlumbBobStackEntry m_stack[kMaxStackDepth];
};

class PlumbBob : public Physics
{
public:
    enum PlumbBob_MotionState
    {
        PLUMB_BOB_MOTION_NONE = 0,
        PLUMB_BOB_MOTION_SNAP_TO_TARGET = 1,
        PLUMB_BOB_MOTION_GRAVITATE_TO_TARGET = 2,
        PLUMB_BOB_MOTION_MOVE_TO_TARGET = 3,
        PLUMB_BOB_MOTION_SETTLING = 4,
        PLUMB_BOB_BOUNCE = 5,
        PLUMB_BOB_BOUNCE_AND_HOLD = 6,
        PLUMB_BOB_BOUNCE_HOLD = 7,

        PLUMB_BOB_MOTION_MAX
    };

    enum PlumbBobFlag
    {
        kFlagVisible = 0,
        kFlagUnknown1 = 1,
        kFlagUnknown2 = 2,
        kFlagUnknown3 = 3,
        kFlagParticlesVisible = 4
    };

public:
    void SetTargetPos(const EVec3* p) { m_targetPos = *p; }
    float GetScale() const { return m_pModel->m_scale; }
    void SetScale(float s) { m_pModel->m_scale = s; }
    void SetBobbing(bool b) { m_pModel->m_bBob = b; }
    void SetRotating(bool b) { m_pModel->m_bRotate = b; }
    bool GetParticleVisibility() const { return m_flags[kFlagParticlesVisible]; }
    void ClearFrameUpdateCount() { m_frameUpdateCount = 0; }
    void GetExtents(EVec2& e) const { m_pModel->GetExtents(e); }
    static void PlumbBobOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    PlumbBob();
    static void StartupAll();
    static void ShutdownAll();
    void Startup();
    void Reset();
    void Shutdown();
    ~PlumbBob();
    void SetState(PlumbBob::PlumbBob_MotionState state);
    unsigned int SetModel(unsigned int resId);
    unsigned int SetShadow(unsigned int resId);
    void SetColor(EVec3* color);
    void SetPlayerColor();
    void SetScaleFromTween(float tween);
    void MorphToArrow();
    void SetMorphTarget(PlumbBob_MorphState target);
    void StartPopEffect();
    void SetHeightOffset(float offset);
    void Update(int);
    void DrawShadow(ERC* prc);
    void Draw(ERC* prc);
    void UpdateModel();
    static void CreateInstance()
    {
        if (s_pPlumbBob == NULL)
        {
            s_pPlumbBob = new PlumbBob();
            if (s_pPlumbBob)
            {
                s_pPlumbBob->SetPlayerColor();
            }
        }
    }
    static PlumbBob* Instance(const PlumbBobOwner* me)
    {
        CreateInstance();
        if (s_pPlumbBob && s_pPlumbBob->m_pOwner == me)
        {
            return s_pPlumbBob;
        }
        return NULL;
    }
    static PlumbBobOwner* GetCreateOwner()
    {
        CreateInstance();
        if (s_pPlumbBob)
        {
            return s_pPlumbBob->m_pOwner;
        }
        return NULL;
    }

    static void SetOwner(PlumbBobOwner* owner)
    {
        CreateInstance();
        if (s_pPlumbBob)
        {
            s_pPlumbBob->m_pOwner = owner;
        }
    }

    static PlumbBob* GetPlumbob() { return s_pPlumbBob ? s_pPlumbBob : NULL; }

    static PlumbBobParms s_plumbBobParms;
    static PlumbBob* s_pPlumbBob;

private:
    ELights m_lights;
    EVec3 m_targetPos;
    EVec3 m_momentum;
    float m_morphScale;
    float m_effectScale;
    int m_scaleDirection;
    int m_morphDirection;
    float m_morphDuration_secs;
    BitFlags<unsigned int> m_flags;
    PlumbBob::PlumbBob_MotionState m_state;
    PlumbBob_EffectState m_effect;
    PlumbBob_MorphState m_morphTarget;
    PlumbBobModel* m_pModel;
    int m_bounceCnt;
    PlumbBobOwner* m_pOwner;
    PlumbBobStack m_ownerStack;
    EOrderTableData m_shadowOtd;
    int m_frameUpdateCount;
};

class PlumbBobParms
{
public:
    virtual ~PlumbBobParms() {}
    PlumbBobParms();
    void SetPiBurpDuration(float duration);
    void Calculate();

    EVec3 m_playerColor;
    float m_bobRange[2];
    float m_height;
    float m_ambScale;
    float m_pi_burp_dur;
    float m_bobThetaScale;
    float m_acceleration;
    float m_velocityDrag;
    float m_velocityMax;
    float m_mass;
    float m_tumbleRate;
    float m_zoomMaxScale;
    float m_bounceZ;
    float m_bounceUpVel;
    float m_bounceMaxVel;
    float m_bounceGravity;
    int m_bounceCount;
    float m_recip_pi_burp_dur;
};

#endif
