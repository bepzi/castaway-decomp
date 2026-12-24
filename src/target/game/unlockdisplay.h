#ifndef TARGET_GAME_UNLOCKDISPLAY_H
#define TARGET_GAME_UNLOCKDISPLAY_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_vec3.h"

class CUnlockDisplayObject;
class ERC;
class EVec3;
struct ObjectDefinition;

enum eUnlockDisplayMode
{
    eUnlockDisplayMode_None = 0,
    eUnlockDisplayMode_object = 1,
    eUnlockDisplayMode_promotion = 2,
    eUnlockDisplayMode_social = 3,

    eUnlockDisplayMode_LAST
};

class CUnlockDisplay
{
public:
    enum eUnlockDisplayStates
    {
        eUnlockDisplayStates_None = 0,
        eUnlockDisplayStates_Init = 1,
        eUnlockDisplayStates_WaitForObjectsReady = 2,
        eUnlockDisplayStates_TriggerAnimations = 3,
        eUnlockDisplayStates_WaitForAllDone = 4,
        eUnlockDisplayStates_Done = 5,

        eUnlockDisplayStates_LAST
    };

public:
    virtual ~CUnlockDisplay();
    void Show() { m_bHide = false; }
    void Hide() { m_bHide = true; }
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    CUnlockDisplay();
    void makeObjects();
    void destroyObjects();
    void SetupForObject(ObjectDefinition* pData, const EVec3& pos, const EVec3& rot, const EVec3& rotAdd);
    void Update();
    void SetDisplayBox(float l, float t, float r, float b);
    void ManualCameraPos(float, float, float);
    void Draw(ERC* prc);
    void SetDirectLight(float r, float g, float b, int index);
    void SetAmbientLight(float r, float g, float b);
    void DrawObjects(ERC* prc);
    void SetMultiColorNumber(int colorIndex);
    void SetDirectLightDir(EVec3 vDir, bool bRelative, int index);
    bool GetBedOtherHalfIDs(unsigned int id, unsigned int& outModel, unsigned int& outAnim);
    void operator delete(void* p) { MainHeap()->Free(p); }

private:
    E3DWindow m_win;
    ELights m_lights;
    CUnlockDisplay::eUnlockDisplayStates m_state;
    eUnlockDisplayMode m_mode;
    bool m_bObjectReady;
    bool m_bDrawEnable;
    bool m_bHide;
    bool m_bDone;
    float m_radius;
    CUnlockDisplayObject* m_objectList;
    float m_displayBoxLeft;
    float m_displayBoxTop;
    float m_displayBoxRight;
    float m_displayBoxBottom;
    float m_fDirectRed;
    float m_fDirectGreen;
    float m_fDirectBlue;
    float m_fAmbientRed;
    float m_fAmbientGreen;
    float m_fAmbientBlue;
    int m_nNumberOfObjects;
    int m_nNumberOfSims;
    float nCamZoomFactor;
    EVec3 m_vCamPosVals;
    bool m_bDirectLightIsRelative[ELights::kMaxDirLights];
    EVec3 m_vDirLightTransform[ELights::kMaxDirLights];
};

#endif
