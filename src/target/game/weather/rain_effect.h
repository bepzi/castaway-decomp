#ifndef TARGET_GAME_WEATHER_RAIN_EFFECT_H
#define TARGET_GAME_WEATHER_RAIN_EFFECT_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rshader.h"

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec2.h"
#include "target/game/level/e_midlotinstance.h"

class EMidLotInstance;
class ERAnim;
class ERC;

static const float kRainBlendDuration = 2.0f;

class RainEffect
{
public:
    static const float INVISIBLE_RAIN_OFFSET;
    static const float VISIBLE_RAIN_OFFSET;

public:
    RainEffect(unsigned int nModelID, unsigned int nCharacterID, unsigned int nAnimID);
    ~RainEffect();
    bool UpdateAssetLoad();
    bool CreateRainInstance();
    void SetRainShaderState();
    void Update();
    void DoAnimation();
    void Draw(ERC* prc);
    void SetRainRate(unsigned int nAnimID, float fBlendDuration);
    void SetWindAcceleration();
    EVec2 GetPositionInFrontOfCamera(float units_in_front);
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }

    void operator delete(void* p) { MainHeap()->Free(p); }

private:
    EMat4 m_windRotMatrix;
    ERModel* m_pModel;
    float m_fRainModelRadius;
    ERCharacter* m_pCharacter;
    ERAnim* m_pAnim;
    MidLotObject m_midLotObjectData;
    EMidLotInstance* m_pMidLotInstance;
    unsigned int m_nBlendAnimID;
    ERAnim* m_pBlendAnim;
    float m_fBlendDuration;
    EVec2 m_vHouseOffset;
};

#endif
