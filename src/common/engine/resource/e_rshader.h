#ifndef COMMON_ENGINE_RESOURCE_E_RSHADER_H
#define COMMON_ENGINE_RESOURCE_E_RSHADER_H
#include <stddef.h>
#include "common/base/core/e_linkedlist.h"
struct EShaderUpdate;

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_array.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/resource/ershaderupdate.h"
#include "common/engine/resource/multishaderinfo.h"
#include "common/engine/resource/shaderinterpolationparams.h"

class EFile;
class EMutex;
class ERC;
struct ERShaderUpdate;
class ERTexture;
class EShader;
struct EShaderDef;
class ETexture;
class ETypeInfo;
class TArrayDefaultAllocator;

enum ERShaderFlags
{
    E_RSHADER_MULTISHADER = 1 << 1,
    E_RSHADER_STATECHANGEPENDING = 1 << 2,
    E_RSHADER_INTERPOLATING = 1 << 3,
    E_RSHADER_WEATHER = 1 << 4,
    E_RSHADER_TIMEOFDAY = 1 << 5,
    E_RSHADER_OBJECTSPECIFIC = 1 << 6
};

class ERShader : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERShader, EResource);
    void* operator new(size_t size) { return _shaderman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _shaderman.Free(p); }
    EShader* GetShader()
    {
        if (m_pShader)
        {
            return m_pShader;
        }
        if (m_pCurrentShader)
        {
            return m_pCurrentShader->m_pShader;
        }
        return NULL;
    }
    void SetShader(EShader* pShader)
    {
        Deallocate();
        m_pShader = pShader;
    }
    ERTexture* GetRTextureForRenderPass(int iRenderPass) { return m_rtextureList[iRenderPass]; }
    ERShader* GetCurrentShader()
    {
        if (IsMultiShader())
        {
            return m_pCurrentShader;
        }
        return NULL;
    }
    void SetCurrentShader(ERShader* pShader)
    {
        if (m_pCurrentShader)
        {
            m_pCurrentShader->DelRef();
        }
        m_pCurrentShader = pShader;
        if (m_pCurrentShader)
        {
            m_pCurrentShader->AddRef();
        }
    }
    bool SupportsMultiShaderStates() { return m_multisi.type == kObjectSpecific; }
    unsigned char GetCurrentGraphicsState() { return m_currentGraphicsState; }
    bool IsStateChangePending() { return (m_shaderFlags & E_RSHADER_STATECHANGEPENDING) != 0; }
    bool IsMultiShader() const { return (m_shaderFlags & E_RSHADER_MULTISHADER) != 0; }
    bool IsTimeOfDayShader() const { return (m_shaderFlags & E_RSHADER_TIMEOFDAY) != 0; }
    bool IsMultiTextureShader()
    {
        if (IsMultiShader())
        {
            return false;
        }
        if (GetShader() && GetShader()->GetShaderDef())
        {
            return (GetShader()->GetShaderDef()->shaderFlags & E_SHADER_MULTITEXTURE) != 0;
        }
        return false;
    }
    void Select(ERC* prc, unsigned int overrideColorId) { GetShader()->Select(prc, overrideColorId); }
    void SelectForShadowMask(ERC* prc) { GetShader()->SelectForShadowMask(prc); }
    ERShader();
    virtual ~ERShader();
    virtual void Load(EFile& s);
    virtual void Refresh(EFile* pFile);
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual bool TryIncrementSubResources();
    virtual void DetachClone()
    {
        if (m_pManager)
        {
            m_pManager = NULL;
        }
    }
    virtual void Update(float deltaTime, int hr, int minute, int weather);
    void Deallocate();
    void DeallocateIncomingShader();
    void CreateEShaderForTexture(ETexture* pTexture);
    ERShader* Clone(unsigned int newResId);
    static void SetDefaultShaderState(int state);
    void DoLoadMultiShader(char* ptr, EShaderDef& sd);
    bool SetCurrentShaderForState(unsigned char state);
    void ChangeCurrentShader(ERShader* pRShader);
    unsigned int GetMultiShaderStateID(int state);
    bool SetShaderASyncForState(int state);
    void DoLoad(EFile& s, EShaderDef& sd);
    char* CopyShedData(EShaderDef& sd, char* ptr);
    void AddToUpdateList();
    void RemoveFromUpdateList();
    bool HasCommonTexture(ERShader* pA, ERShader* pB);
    void UpdateWeatherShader(int state);
    void UpdateTimeOfDayShader();
    void InterpolateShaders(float deltaTime);
    void BlendCurrentShader(float ratio);
    static void UpdateAll(float deltaTime, int hr, int minute, int weather);
    static void InitDayNightShaders(int hr, int minute);
    void SetDayNightShaderToClosestTime(int hr, int minute);
    void ReplaceTexture(ERTexture* pT, int iRenderPass);
    void SwapTexture(ERTexture* pT, int iRenderPass);

    static TLinkedList<ERShaderUpdate, offsetof(ERShaderUpdate, pLast), offsetof(ERShaderUpdate, pNext)> s_updateList;
    static EMutex s_updateListMutex;
    static unsigned char m_defaultShaderState;

private:
    EShader* m_pShader;
    ERShader* m_pCurrentShader;
    ERShader* m_pIncomingResShader;
    TArray<ERTexture*, TArrayDefaultAllocator> m_rtextureList;
    TArray<unsigned int, TArrayDefaultAllocator> m_rtextureIdList;
    unsigned int m_multiTextureCount;
    ERTexture** m_prtextureList;
    unsigned int* m_multiTextureIdList;
    MultiShaderInfo m_multisi;
    unsigned char m_currentGraphicsState;
    ERShaderUpdate* m_pUpdate;
    unsigned int m_shaderFlags;
    unsigned int m_incomingShaderId;
    float m_timeSinceLastUpdate;
    unsigned char m_curStateIdx;
    unsigned char m_lastStateIdx;
    unsigned char m_hours;
    unsigned char m_minutes;
    ShaderInterpolationParams* m_pInterpParams;
};

extern unsigned int _shaderVersion;
extern unsigned int* _localizationShaders;
extern unsigned int _localizationShadersCount;

#endif
