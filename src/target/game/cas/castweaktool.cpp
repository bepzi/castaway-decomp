#include "common/base/core/e_vec3.h"
#include "target/game/cas/castweaktool.h"

CasTweakTool _gCasTweakTool;

CasTweakTool::CasTweakTool()
{
    m_ssOpeningDuration = 5.0f;
    m_ssFishingDuration = 5.0f;
    m_ssDrinkingDuration = 5.0f;
    m_ssSingingDuration = 5.0f;
    m_ssCapsizingDuration = 5.0f;
    m_ssClosingDuration = 0.0f;
    m_ssFadeInDuration = 0.75f;
    m_ssFadeOutDuration = 2.0f;
}

CasTweakTool::~CasTweakTool() {}

void CasTweakTool::GetCamera(EVec3& outPos, EVec3& outTarget) const
{
    outPos = m_cameraPos;
    outTarget = m_cameraTarget;
}

void CasTweakTool::SetCamera(const EVec3& pos, const EVec3& target)
{
    m_cameraPos = pos;
    m_cameraTarget = target;
}
