#ifndef CASTWEAKTOOL_H
#define CASTWEAKTOOL_H

#include "common/base/core/e_vec3.h"

class CasTweakTool
{
public:
    virtual ~CasTweakTool();
    CasTweakTool();
    void GetCamera(EVec3& outPos, EVec3& outTarget) const;
    void SetCamera(const EVec3& pos, const EVec3& target);

private:
    EVec3 m_cameraPos;
    EVec3 m_cameraTarget;
    float m_ssOpeningDuration;
    float m_ssFishingDuration;
    float m_ssDrinkingDuration;
    float m_ssSingingDuration;
    float m_ssCapsizingDuration;
    float m_ssClosingDuration;
    float m_ssFadeInDuration;
    float m_ssFadeOutDuration;
};

extern CasTweakTool _gCasTweakTool;

#endif
