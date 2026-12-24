#ifndef TARGET_GAME_SIMCACHERENDERMGR_H
#define TARGET_GAME_SIMCACHERENDERMGR_H

#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/family.h"

class CachedSimRenderer;
class EMat4;
class ERC;

class CachedSimRenderManager
{
public:
    static const int kNumRenderers = kMaxSimsPerFamily;

public:
    CachedSimRenderManager();
    void Shutdown();
    void RemoveOneRenderer(unsigned int i);
    void RemoveAllCachedSimsForRendering();
    void AddSimForRendering(unsigned int index);
    void AddAllCachedSimsForRendering();
    void TurnOffAllSims();
    void SetSimRenderToggle(unsigned int index, bool b);
    void SetAllSimPositions(EVec3 vPos);
    void SetSimPosition(unsigned int index, EVec3 vPos);
    void SetSimAnimation(unsigned int index, const char* szAnim);
    void GetSimBoneOrientation(unsigned int index, int bone, EMat4& mOrient);
    void Update();
    void Render(ERC* prc);
    void TurnOnBoneRendering();
    void TurnOffBoneRendering();

private:
    CachedSimRenderer* m_SimCacheRenderers[kNumRenderers];
    bool m_bSimCacheRenderToggles[kNumRenderers];
    bool m_bUseBoneRendering;
};

#endif
