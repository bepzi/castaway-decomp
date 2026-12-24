#include "target/game/plumbbob.h"
#include "target/game/physics.h"
#include "target/game/plumbbobmodel.h"
#include "target/game/assets/models.h"
#include "common/base/e_standard_macros.h"

PlumbBob* PlumbBob::s_pPlumbBob;
PlumbBobParms PlumbBob::s_plumbBobParms;

static const float kEffectScaleSpeed = 3.0f;
static const float kMinEffectScale = 0.8f;
static const float kMaxEffectScale = 1.25f;

static const float kMorphScaleSpeed = 6.0f;
static const float kMaxMorphScale = 1.2f;
static const float kMaxMorphDuration = 3.0f;

void PlumbBobStack::Push(const EVec3& targetPos, PlumbBobOwner* pOwner)
{
    if (m_stackDepth < kMaxStackDepth)
    {
        PlumbBobStackEntry& entry = m_stack[m_stackDepth++];
        entry.m_targetPos = targetPos;
        entry.m_pOwner = pOwner;
    }
}

void PlumbBobStack::Pop(EVec3& targetPos, PlumbBobOwner*& pOwner)
{
    if (m_stackDepth > 0)
    {
        m_stackDepth--;
        targetPos = m_stack[m_stackDepth].m_targetPos;
        pOwner = m_stack[m_stackDepth].m_pOwner;
    }
}

void PlumbBobStack::Reset() { m_stackDepth = 0; }

void PlumbBob::PlumbBobOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    ((PlumbBob*)otd)->DrawShadow(renderParam.prc);
    renderParam.DirtyShader();
    renderParam.DirtyModelMatrix();
    renderParam.DirtyViewMatrix();
    renderParam.DirtyLights();
}

PlumbBob::PlumbBob()
    : m_lights()
    , m_targetPos(0.0f)
    , m_momentum(0.0f)
    , m_morphScale(1.0f)
    , m_effectScale(1.0f)
    , m_scaleDirection(0)
    , m_morphDirection(0)
    , m_morphDuration_secs(0.0f)
    , m_flags(0)
    , m_state(PLUMB_BOB_MOTION_NONE)
    , m_effect(PLUMB_BOB_EFFECT_NONE)
    , m_morphTarget(PLUMB_BOB_MORPHTARGET_PLUMBBOB)
    , m_pModel(NULL)
    , m_bounceCnt(0)
    , m_pOwner(NULL)
    , m_ownerStack()
    , m_shadowOtd()
{
    m_lights.numPoint = 0;
    m_lights.numDir = 1;

    m_shadowOtd.SetDefaults();
    m_shadowOtd.sortMode = E_SHADER_SORT_FLOOR;
    m_shadowOtd.pfnCallback = PlumbBobOrderTableCallback;

    m_flags.setFlag(kFlagVisible);
    m_flags.clearFlag(kFlagUnknown1);
    m_flags.clearFlag(kFlagUnknown2);
    m_flags.clearFlag(kFlagUnknown3);
    m_flags.setFlag(kFlagParticlesVisible);
}

void PlumbBob::StartupAll()
{
    CreateInstance();
    PlumbBob* pPlumbBob = s_pPlumbBob;
    if (pPlumbBob)
    {
        pPlumbBob->Startup();
    }
}

void PlumbBob::ShutdownAll()
{
    if (s_pPlumbBob)
    {
        s_pPlumbBob->Shutdown();
        SAFE_DELETE(s_pPlumbBob);
    }
}

void PlumbBob::Startup()
{
    if (m_pModel == NULL)
    {
        m_pModel = new PlumbBobModel();
        SetModel(kModel_diamond);
        SetShadow(0);
        m_pModel->m_baseHeightOffset = s_plumbBobParms.m_height;
    }
}

void PlumbBob::Reset()
{
    m_ownerStack.Reset();
    m_pOwner = NULL;
    SetModel(kModel_diamond);
    SetPlayerColor();
}

void PlumbBob::Shutdown()
{
    m_ownerStack.Reset();
    m_pOwner = NULL;
    SAFE_DELETE(m_pModel);
}

PlumbBob::~PlumbBob() { Shutdown(); }

void PlumbBob::SetState(PlumbBob::PlumbBob_MotionState state)
{
    if (state == m_state)
    {
        return;
    }

    m_state = state;
    switch (state)
    {
        case PLUMB_BOB_BOUNCE:
        case PLUMB_BOB_BOUNCE_AND_HOLD:
            SetTargetPos(&PhysicsGetPos());
            PhysicsSetDrag(0.0f);
            PhysicsSetVelocity(EVec3(0.0f, 0.0f, s_plumbBobParms.m_bounceUpVel));
            PhysicsSetMaxVelocity(s_plumbBobParms.m_bounceMaxVel);
            PhysicsSetAcceleration(EVec3(0.0f, 0.0f, s_plumbBobParms.m_bounceGravity));
            m_bounceCnt = 0;
            break;
        default:
            break;
    }
}

unsigned int PlumbBob::SetModel(unsigned int resId)
{
    if (m_pModel)
    {
        return m_pModel->SetModel(resId);
    }
    return 0;
}

unsigned int PlumbBob::SetShadow(unsigned int resId)
{
    if (m_pModel)
    {
        return m_pModel->SetShadow(resId);
    }
    return 0;
}

void PlumbBob::SetColor(EVec3* color)
{
    m_lights.dir[0].vColor = *color;
    m_lights.amb.vColor = *color * s_plumbBobParms.m_ambScale;
}

void PlumbBob::SetPlayerColor() { SetColor(&s_plumbBobParms.m_playerColor); }

void PlumbBob::SetScaleFromTween(float tween)
{
    if (!_globals.m_pCameraDirector->IsInControl())
    {
        m_pModel->m_scale = 1.0f + (s_plumbBobParms.m_zoomMaxScale - 1.0f) * tween;
    }
    else
    {
        m_pModel->m_scale = 1.0f;
    }
}

void PlumbBob::MorphToArrow() { m_morphTarget = PLUMB_BOB_MORPHTARGET_ARROW; }

void PlumbBob::SetMorphTarget(PlumbBob_MorphState target)
{
    if (m_morphTarget != target)
    {
        m_morphTarget = target;
        m_morphDuration_secs = 0.0f;
    }
}

void PlumbBob::StartPopEffect()
{
    if (m_effect == PLUMB_BOB_EFFECT_NONE)
    {
        m_effect = PLUMB_BOB_EFFECT_POP;
        m_scaleDirection = 1;
    }
}

void PlumbBob::SetHeightOffset(float offset)
{
    if (m_pModel)
    {
        m_pModel->m_baseHeightOffset = offset;
    }
}

void PlumbBob::Update(int)
{
    m_flags.clearFlag(kFlagUnknown1);
    if (++m_frameUpdateCount > 1)
    {
        return;
    }

    PhysicsSetPos(m_targetPos);
    SetScaleFromTween(_gd.GetPlayerCamera()->GetCurZoomRatio());

    switch (m_effect)
    {
        case PLUMB_BOB_EFFECT_NONE:
            m_scaleDirection = 0;
            m_effectScale = 1.0f;
            break;

        case PLUMB_BOB_EFFECT_POP:
        {
            float inc = kEffectScaleSpeed * _dt;
            if (m_scaleDirection >= 0)
            {
                m_effectScale += inc;
                if (m_effectScale > kMaxEffectScale)
                {
                    m_scaleDirection = -1;
                }
            }
            else
            {
                m_effectScale -= inc;
                if (m_effectScale < kMinEffectScale)
                {
                    m_scaleDirection = 1;
                }
            }

            SetScale(GetScale() * m_effectScale);
            break;
        }

        default:
            break;
    }

    float inc = kMorphScaleSpeed * _dt;
    int morphToModel;
    PlumbBob_EffectState postMorphEffect;

    if (m_morphDuration_secs > kMaxMorphDuration)
    {
        m_morphTarget = PLUMB_BOB_MORPHTARGET_PLUMBBOB;
    }

    switch (m_morphTarget)
    {
        case PLUMB_BOB_MORPHTARGET_ARROW:
            morphToModel = kModel_arrow_down;
            postMorphEffect = PLUMB_BOB_EFFECT_POP;
            m_morphDuration_secs = 0.0f;
            m_morphTarget = PLUMB_BOB_MORPHTARGET_PLUMBBOB;
            break;
        case PLUMB_BOB_MORPHTARGET_REPSTAR:
            morphToModel = kModel_rep_star;
            postMorphEffect = PLUMB_BOB_EFFECT_NONE;
            m_morphDuration_secs += _dt;
            break;
        case PLUMB_BOB_MORPHTARGET_REPSTAR_BROKEN:
            morphToModel = kModel_rep_star; // POTENTIAL RETAIL BUG: not kModel_rep_star_broken
            postMorphEffect = PLUMB_BOB_EFFECT_NONE;
            m_morphDuration_secs += _dt;
            break;
        case PLUMB_BOB_MORPHTARGET_PLUMBBOB:
        default:
            morphToModel = kModel_diamond;
            postMorphEffect = PLUMB_BOB_EFFECT_NONE;
            m_morphDuration_secs = 0.0f;
            break;
    }

    unsigned int resID = 0;
    if (m_pModel)
    {
        resID = m_pModel->GetModel()->GetResId();
    }

    if (resID == kModel_rep_star_broken && m_morphScale == 1.0f &&
        m_morphTarget == PLUMB_BOB_MORPHTARGET_REPSTAR_BROKEN)
    {
        if (m_morphTarget == PLUMB_BOB_MORPHTARGET_REPSTAR_BROKEN)
        {
            SetModel(kModel_rep_star_broken);
        }
        m_effect = postMorphEffect;
        m_morphDirection = 0;
    }
    else if ((int)resID == morphToModel && m_morphScale == 1.0f)
    {
        m_effect = postMorphEffect;
        m_morphDirection = 0;
    }
    else
    {
        if ((int)resID != morphToModel)
        {
            if (m_morphDirection >= 0)
            {
                m_morphScale += inc;
                if (m_morphScale > kMaxMorphScale)
                {
                    m_morphDirection = -1;
                }
            }
            else
            {
                m_morphScale -= inc;
                if (m_morphScale <= inc)
                {
                    SetModel(morphToModel);
                    m_morphDirection = 1;
                }
            }
        }
        else if (m_morphDirection >= 0)
        {
            m_morphScale += inc;
            if (m_morphScale >= kMaxMorphScale)
            {
                m_morphDirection = -1;
            }
        }
        else
        {
            m_morphScale -= inc;
            if (m_morphScale <= 1.0f)
            {
                m_morphScale = 1.0f;
            }
        }

        SetScale(GetScale() * m_morphScale);
    }

    if (m_pModel)
    {
        m_pModel->m_position = PhysicsGetPos();
        m_pModel->Update();
    }
}

void PlumbBob::DrawShadow(ERC* prc)
{
    prc->Lights(&m_lights);
    m_pModel->m_position = PhysicsGetPos();
    m_pModel->DrawShadow(prc);
}

void PlumbBob::Draw(ERC* prc)
{
    cXPerson* plumbbobPerson = _globals._pSelectedSim;
    if (plumbbobPerson)
    {
        ESim* sim = plumbbobPerson->GetESimPerson();
        if (sim)
        {
            unsigned int plumbbobState = sim->GetPlumbBobState();
            switch (plumbbobState)
            {
                case kHeadMarkerSkill:
                case kHeadMarkerSkillOut:
                case kHeadMarkerSkillIn:
                    return;
                default:
                    switch (plumbbobPerson->GetSimType())
                    {
                        case PersistentData::kCat:
                        case PersistentData::kLargeDog:
                        case PersistentData::kSmallDog:
                            return;
                    }
                    break;
            }
        }
    }

    if (!m_flags[kFlagVisible])
    {
        return;
    }
    if (!m_pModel || !m_pModel->GetModel())
    {
        return;
    }

    ESimsCam* pCam = _globals.GetCam();
    m_lights.dir[0].vDir = pCam->GetTarget() - pCam->GetEye();
    float swapTmp = m_lights.dir[0].vDir.y;
    m_lights.dir[0].vDir.y = m_lights.dir[0].vDir.x;
    m_lights.dir[0].vDir.x = -swapTmp;
    m_lights.dir[0].vDir.z = PhysicsGetPos().z;
    m_lights.dir[0].vDir.Normalize();

    if (!_globals._pCurCameraDirector || !_globals._pCurCameraDirector->IsInControl())
    {
        DrawShadow(prc);
    }

    prc->Lights(&m_lights);
    m_pModel->Draw(prc);
}

void PlumbBob::UpdateModel() { m_pModel->Update(); }

PlumbBobParms::PlumbBobParms()
    : m_height(0.62f)
    , m_ambScale(0.3f)
    , m_pi_burp_dur(0.5f)
    , m_bobThetaScale(3.0f)
    , m_acceleration(90.0f)
    , m_velocityDrag(0.1f)
    , m_velocityMax(30.0f)
    , m_mass(0.05f)
    , m_tumbleRate(0.0f)
    , m_zoomMaxScale(2.25f)
    , m_bounceZ(-0.5f)
    , m_bounceUpVel(-3.0f)
    , m_bounceMaxVel(25.0f)
    , m_bounceGravity(-9.0f)
    , m_bounceCount(1)
{
    m_playerColor = EVec3(0.51f, 1.99f, 0.72f);
    m_bobRange[0] = -0.03f;
    m_bobRange[1] = 0.03f;
    Calculate();
}

void PlumbBobParms::SetPiBurpDuration(float duration)
{
    m_pi_burp_dur = duration;
    Calculate();
}

void PlumbBobParms::Calculate() { m_recip_pi_burp_dur = 1.0f / m_pi_burp_dur; }
