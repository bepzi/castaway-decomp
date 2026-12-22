#ifndef TARGET_GAME_ESPRITERENDER_H
#define TARGET_GAME_ESPRITERENDER_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/core/e_ordertabledata.h"

struct ELevelDrawData;
class EOrderTableData;
class ERC;
class ERModel;
class ERShader;
class EVec3;
class cXObject;

static const float kPopGrowPortion = 0.7f;
static const float kPopSettlePortion = 0.3f;

class ESpriteRender
{
public:
    static const float SKILLMETER_TRANSITION_TIME;
    static const float SKILLMETER_POP_MAXSIZE;

public:
    struct SpriteData;
    struct SpriteData
    {
        EVec2 m_vWH;
        EVec3 m_vPos;
        EVec4 m_vColor;
    };

    friend class ESpriteRenderMan;

    virtual ~ESpriteRender();
    ESpriteRender();
    void DeleteShaders();
    void Update();
    void DrawIntoOrderTable();
    static void SpriteRenderOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* potd);
    void DrawDirectly(ERC* prc);
    void SetSprite();
    bool SetUpRect(ERC* prc, const EVec3& vPos, float xSize, float ySize, ESpriteRender::SpriteData& data) const;
    bool SetUpDoubleRect(ERC* prc,
                         const EVec3& vPos,
                         float xSize,
                         float ySize,
                         ERShader* shaderLeft,
                         ERShader* shaderRight,
                         ESpriteRender::SpriteData& data);
    void SetSkillMeterState(int newState);
    float UpdateSkillMeter(EVec3& vInnerColor, EVec3& vOuterColor);
    void DrawSkillMeter(ERC* prc);
    void UpdateSkillMeter();
    void* operator new(size_t) { return MainHeap()->MallocAlignedWrapper(sizeof(ESpriteRender), 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    cXObject* GetObject() { return m_pObj; }
    bool GetMarked() const { return bMarked; }
    bool GetMarkedAsNew() const { return bMarkedAsNew; }
    void Mark() { bMarked = true; }

    void MarkAsNew() { bMarkedAsNew = true; }

    void SetSkillmeterValue(float v) { m_skillMeterValue = v; }

protected:
    bool bMarked;
    bool bMarkedAsNew;
    int m_skillMeterState;
    float m_skillMeterValue;
    float m_skillMeterTransitionTime;
    ERModel* m_pSkillMeter;
    cXObject* m_pObj;
    unsigned int m_shaderId;
    ERShader* m_shader;
    unsigned int m_shaderBackId;
    ERShader* m_shaderBack;
    unsigned int m_shaderOverlayId;
    ERShader* m_shaderOverlay;
    ERShader* m_shaderOnes;
    int m_shaderOnesId;
    ERShader* m_shaderTens;
    int m_shaderTensId;
    ESpriteRender::SpriteData m_foreData;
    ESpriteRender::SpriteData m_backData;
    ESpriteRender::SpriteData m_overlayData;
    EOrderTableData m_otd;
    EVec3 m_sortPos;
};

extern unsigned int gValueIndexShaders[10];

#endif
