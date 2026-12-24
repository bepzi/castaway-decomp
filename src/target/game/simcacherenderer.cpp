#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/utility/qtimer.h"

#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/simrenderer.h"
#include "common/base/core/e_mat4.h"
#include "target/game/sequencemgr.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"

class CachedSimRenderer
{
public:
    CachedSimRenderer(SimModelTSC6* pSimModel);
    ~CachedSimRenderer();
    void SetSimModel(SimModelTSC6* pSimModel);
    void SetupAnimController();
    void SetPos(EVec3& pos);
    void SetAnim(const char* szAnim);
    void Update();
    void Render(ERC* prc);
    void GetBoneOrientation(int index, EMat4& orient);
    void SetIndex(unsigned int index);
    void TurnOnBoneRendering();
    void TurnOffBoneRendering();

    static EVec3 kDefaultSimPosition;

private:
    SimModelTSC6* m_pSimModel;
    EAnimController m_AC;
    EVec3 m_vPos;
    float m_fRot;
    const char* m_szAnim;
    unsigned int m_index;
    bool m_bUseBoneRendering;
};

EVec3 CachedSimRenderer::kDefaultSimPosition(0.0f, 0.0f, 0.0f);

CachedSimRenderer::CachedSimRenderer(SimModelTSC6* pSimModel) : m_pSimModel(pSimModel), m_vPos(kDefaultSimPosition)
{
    m_fRot = 0.0f;
    m_szAnim = NULL;
    m_index = 0;
    m_bUseBoneRendering = false;
    if (m_pSimModel)
    {
        SetupAnimController();
    }
}

CachedSimRenderer::~CachedSimRenderer() {}

void CachedSimRenderer::SetSimModel(SimModelTSC6* pSimModel)
{
    m_pSimModel = pSimModel;
    if (m_pSimModel)
    {
        SetupAnimController();
    }
}

void CachedSimRenderer::SetupAnimController()
{
    m_AC.SetModelScaler(kModelFixedToFloat);
    m_AC.SetGlobalSpeed(1.0f);
    m_AC.Init(kCharacter_female_adult, E_AC_SIM_TYPE, 0);
    m_AC.SetTrackAnim(E_AC_IDLE_TRACK, kAnimation_a_idle_wr, E_AC_BLEND_DEFAULT, -1.0f, NULL);
}

void CachedSimRenderer::SetPos(EVec3& pos) { m_vPos = pos; }

void CachedSimRenderer::SetAnim(const char* szAnim)
{
    m_szAnim = szAnim;
    m_AC.SetTrackAnim(E_AC_IDLE_TRACK, szAnim);
}

void CachedSimRenderer::Update()
{
    EMat4 mSimOrient;
    mSimOrient.Id();
    if (m_bUseBoneRendering)
    {
        SequenceManager::GetSingleton()->GetSimOrientationForBoneRendering(m_index, mSimOrient);
    }
    else
    {
        EVec3 vScale(1.0f, 1.0f, 1.0f);
        EVec3 mRot(0.0f, 0.0f, m_fRot);
        EAnimController::CalcOrientMatrix(m_vPos, mRot, vScale, mSimOrient);
    }

    m_AC.Update(NULL, NULL, EVec3(1.0f));
    m_AC.Compute(mSimOrient);
}

void CachedSimRenderer::Render(ERC* prc)
{
    int nNodes = m_AC.GetNodeCount();
    EMat4* pmNodes = m_AC.GetNodeMatrices();
    prc->ModelMatrixList(pmNodes, nNodes);
    SimRenderer::Render(prc, m_pSimModel, m_AC, NULL, pmNodes, nNodes, true, true, true);
}

void CachedSimRenderer::GetBoneOrientation(int index, EMat4& orient)
{
    if (index < m_AC.GetNodeCount())
    {
        m_AC.CalcNodeOrient(index, orient);
    }
}

void CachedSimRenderer::SetIndex(unsigned int index) { m_index = index; }

void CachedSimRenderer::TurnOnBoneRendering() { m_bUseBoneRendering = true; }

void CachedSimRenderer::TurnOffBoneRendering() { m_bUseBoneRendering = false; }
