#include "common/engine/resource/e_rshader.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_dataheader.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/graphics/e_texture.h"
#include <EASTL/vector.h>
#include "common/base/core/e_automutex.h"
#include "common/engine/resource/ershaderupdate.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/resource/shaderinterpolationparams.h"
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_string.h"
#include "common/base/e_standard_macros.h"

static const unsigned int kShaderVersionMultiTexture = 20;
static const unsigned int kShaderVersionMin = 22;
static const unsigned int kShaderVersionShedData = 23;
static const unsigned int kShaderVersionSortModes = 25;
static const unsigned int kShaderVersionMax = 25;
static const unsigned int kHeaderMultiShader = 1; // EDataHeader::m_reserved
static const int kLocalizedStateIdx = 1;
static const int kTimeStatesPerHour = 4;
static const int kMinutesPerTimeState = 60 / kTimeStatesPerHour;

unsigned int _shaderVersion = kShaderVersionMax;
unsigned int* _localizationShaders;
unsigned int _localizationShadersCount;
TLinkedList<ERShaderUpdate, offsetof(ERShaderUpdate, pLast), offsetof(ERShaderUpdate, pNext)> ERShader::s_updateList;
EMutex ERShader::s_updateListMutex;
unsigned char ERShader::m_defaultShaderState;
E_IMPLEMENT_TYPE(ERShader, 2);

static inline EMutex* UpdateListMutex() { return &ERShader::s_updateListMutex; }

ERShader::ERShader() : m_pShader(NULL), m_pCurrentShader(NULL), m_pIncomingResShader(NULL)
{
    m_multiTextureCount = 0;
    m_prtextureList = NULL;
    m_multiTextureIdList = NULL;
    m_multisi.type = kBadShader;
    m_multisi.blendInDuration = 0.0f;
    m_multisi.shaderCount = 0;
    m_multisi.shaderStateIdxList = NULL;
    m_multisi.shaderIdList = NULL;
    m_currentGraphicsState = 0;
    m_pUpdate = NULL;
    m_shaderFlags = 0;
    m_incomingShaderId = 0;
    m_timeSinceLastUpdate = 0.0f;
    m_curStateIdx = 0;
    m_lastStateIdx = 0;
    m_hours = 0;
    m_minutes = 0;
    m_pInterpParams = NULL;
}

inline MultiShaderInfo::~MultiShaderInfo()
{
    if (shaderStateIdxList)
    {
        _shaderman.Free(shaderStateIdxList);
        shaderStateIdxList = NULL;
    }
    if (shaderIdList)
    {
        _shaderman.Free(shaderIdList);
        shaderIdList = NULL;
    }
}

inline void ERShader::operator delete(void* p) { _shaderman.Free(p); }

inline void MultiShaderInfo::Allocate()
{
    if (shaderStateIdxList)
    {
        _shaderman.Free(shaderStateIdxList);
        shaderStateIdxList = NULL;
    }
    if (shaderIdList)
    {
        _shaderman.Free(shaderIdList);
        shaderIdList = NULL;
    }

    if (shaderCount)
    {
        shaderStateIdxList = (unsigned char*)_shaderman.Alloc(shaderCount, 8);
        shaderIdList = (unsigned int*)_shaderman.Alloc(shaderCount * sizeof(*shaderIdList), 8);
    }
}

inline void* ERShaderUpdate::operator new(size_t size) { return _shaderman.Alloc(size, 8); }

inline void* ShaderInterpolationParams::operator new(size_t size) { return _shaderman.Alloc(size, 16); }
inline void ShaderInterpolationParams::operator delete(void* p) { _shaderman.Free(p); }

inline ShaderInterpolationParams::ShaderInterpolationParams(int count)
{
    alphaTestThreshold.SetSize(count, 0);
    blendFix.SetSize(count, 0);
    mipMapShift.SetSize(count, 0);
    for (int i = 0; i < count; i++)
    {
        alphaTestThreshold[i] = 0.0f;
        mipMapShift[i] = 0.0f;
        blendFix[i] = 0;
    }
}

inline ShaderInterpolationParams::ShaderInterpolationParams(EShader* pShader)
{
    alphaTestThreshold.SetSize(pShader->GetShaderDef()->nRenderPasses, 0);
    blendFix.SetSize(pShader->GetShaderDef()->nRenderPasses, 0);
    mipMapShift.SetSize(pShader->GetShaderDef()->nRenderPasses, 0);
    for (int i = 0; i < pShader->GetShaderDef()->nRenderPasses; i++)
    {
        alphaTestThreshold[i] = pShader->GetShaderDef()->rp[i].alphaTestThreshold;
        blendFix[i] = pShader->GetShaderDef()->rp[i].blendFix;
        mipMapShift[i] = pShader->GetShaderDef()->rp[i].mipmapShift;
    }

    mat.vAmbientColor = pShader->GetMaterial()->vAmbientColor;
    mat.vDiffuseColor = pShader->GetMaterial()->vDiffuseColor;
}

ERShader::~ERShader() { Deallocate(); }

void ERShader::Deallocate()
{
    DelRefSubResources();
    if (m_pShader)
    {
        EShaderDef* sd = &m_pShader->m_sd;
        if (sd->rp[0].sequenceIdxList)
        {
            _shaderman.Free(sd->rp[0].sequenceIdxList);
            sd->rp[0].sequenceIdxList = NULL;
        }
        if (sd->rp[0].ppTextureList)
        {
            _shaderman.Free(sd->rp[0].ppTextureList);
            sd->rp[0].ppTextureList = NULL;
        }

        _pGfx->Destroy(m_pShader);
        m_pShader = NULL;
    }

    m_multiTextureCount = 0;
    m_timeSinceLastUpdate = 0.0f;
    _shaderman.Free(m_prtextureList);
    _shaderman.Free(m_multiTextureIdList);
    delete m_pInterpParams;
    m_prtextureList = NULL;
    m_multiTextureIdList = NULL;
    m_pInterpParams = NULL;
}

void ERShader::DelRefSubResources()
{
    RemoveFromUpdateList();
    DeallocateIncomingShader();

    if (m_shaderFlags & E_RSHADER_MULTISHADER)
    {
        SAFE_DEL_REF(m_pCurrentShader);
        m_curStateIdx = 0;
        m_currentGraphicsState = 0;
        for (int crp = 0; crp < m_rtextureList.GetSize(); crp++)
        {
            m_rtextureList[crp] = NULL;
            m_rtextureIdList[crp] = 0;
        }
        return;
    }

    for (int crp = 0; crp < m_rtextureList.GetSize(); crp++)
    {
        if (m_rtextureList[crp] && (!m_pManager || m_rtextureIdList[crp]) && m_rtextureList[crp]->GetNumRefs() != 0)
        {
            m_rtextureIdList[crp] = m_rtextureList[crp]->GetResId();
            m_rtextureList[crp]->DelRef();
            m_rtextureList[crp] = NULL;
        }
    }

    for (unsigned char i = 0; i < m_multiTextureCount; i++)
    {
        if (m_prtextureList[i])
        {
            m_multiTextureIdList[i] = m_prtextureList[i]->GetResId();
            m_prtextureList[i]->DelRef();
            m_prtextureList[i] = NULL;
        }
    }
}

#pragma auto_inline off
void ERShader::DeallocateIncomingShader()
{
    SAFE_DEL_REF(m_pIncomingResShader);
    if (m_shaderFlags & E_RSHADER_STATECHANGEPENDING)
    {
        _shaderman.DelRefAsync(m_incomingShaderId, EResourceManager::ENABLE_CACHING);
        m_shaderFlags &= ~E_RSHADER_STATECHANGEPENDING;
        m_incomingShaderId = 0;
    }
    m_shaderFlags &= ~E_RSHADER_INTERPOLATING;
    SAFE_DELETE(m_pInterpParams);
    m_timeSinceLastUpdate = 0.0f;
}
#pragma auto_inline reset

void ERShader::AddRefSubResources()
{
    if (IsMultiShader())
    {
        bool shouldUseLoc = false;
        if (_localizationShaders)
        {
            unsigned int i;
            for (i = 0; i < _localizationShadersCount; i++)
            {
                if (_localizationShaders[i] == GetResId())
                {
                    break;
                }
            }
            if (i != _localizationShadersCount)
            {
                m_curStateIdx = kLocalizedStateIdx;
                shouldUseLoc = true;
            }
        }

        if (shouldUseLoc)
        {
            SetCurrentShaderForState(m_multisi.shaderStateIdxList[m_curStateIdx]);
        }
        else if (m_defaultShaderState < m_multisi.shaderCount)
        {
            SetCurrentShaderForState(m_multisi.shaderStateIdxList[m_defaultShaderState]);
        }
        else
        {
            SetCurrentShaderForState(m_multisi.shaderStateIdxList[0]);
        }

        AddToUpdateList();
        return;
    }

    EShader* pShader = GetShader();
    if (IsMultiTextureShader())
    {
        for (unsigned char i = 0; i < m_multiTextureCount; i++)
        {
            if (!pShader->m_sd.rp[0].ppTextureList[i])
            {
                continue;
            }

            m_prtextureList[i] = _textureman.AddRef(m_multiTextureIdList[i], NULL, 0);
            if (m_prtextureList[i])
            {
                GetShader()->SetMultiTexture(m_prtextureList[i]->m_pTexture, i);
            }
        }
        return;
    }

    for (int crp = 0; crp < pShader->m_sd.nRenderPasses; crp++)
    {
        if (!pShader->m_sd.rp[crp].pTexture)
        {
            continue;
        }

        m_rtextureList[crp] = _textureman.AddRef(m_rtextureIdList[crp], NULL, 0);
        if (!m_rtextureList[crp])
        {
            EString str;
            str.Format("Could not AddRef texture with id %d for pass %d!\n", m_rtextureIdList[crp], crp);
        }
        else
        {
            GetShader()->SetTexture(m_rtextureList[crp]->m_pTexture, crp);
        }
    }
}

bool ERShader::TryIncrementSubResources()
{
    if (IsMultiShader())
    {
        bool shouldUseLoc = false;
        if (_localizationShaders)
        {
            unsigned int i;
            for (i = 0; i < _localizationShadersCount; i++)
            {
                if (_localizationShaders[i] == GetResId())
                {
                    break;
                }
            }
            if (i != _localizationShadersCount)
            {
                m_curStateIdx = kLocalizedStateIdx;
                shouldUseLoc = true;
            }
        }

        unsigned int useState;
        if (shouldUseLoc)
        {
            useState = m_multisi.shaderStateIdxList[m_curStateIdx];
        }
        else if (m_defaultShaderState < m_multisi.shaderCount)
        {
            useState = m_multisi.shaderStateIdxList[m_defaultShaderState];
        }
        else
        {
            useState = m_multisi.shaderStateIdxList[0];
        }

        unsigned int useShaderId = GetMultiShaderStateID(useState);
        EResource* pShader = NULL;
        if (!_shaderman.TryIncrementResource(useShaderId, &pShader))
        {
            return false;
        }

        SetCurrentShaderForState(useState);
        pShader->DelRef();
        AddToUpdateList();
        return true;
    }

    EShader* pShader = GetShader();
    if (IsMultiTextureShader())
    {
        for (unsigned char i = 0; i < m_multiTextureCount; i++)
        {
            if (!pShader->m_sd.rp[0].ppTextureList[i] ||
                _textureman.TryIncrementResource(m_multiTextureIdList[i], (EResource**)&m_prtextureList[i]))
            {
                continue;
            }

            for (int undo = i - 1; undo >= 0; undo--)
            {
                if (pShader->m_sd.rp[0].ppTextureList[undo])
                {
                    m_prtextureList[undo]->DelRef();
                    m_prtextureList[undo] = NULL;
                }
            }
            return false;
        }

        for (unsigned char i = 0; i < m_multiTextureCount; i++)
        {
            if (pShader->m_sd.rp[0].ppTextureList[i])
            {
                GetShader()->SetMultiTexture(m_prtextureList[i]->m_pTexture, i);
            }
        }
    }
    else
    {
        for (int crp = 0; crp < pShader->m_sd.nRenderPasses; crp++)
        {
            if (!pShader->m_sd.rp[crp].pTexture ||
                _textureman.TryIncrementResource(m_rtextureIdList[crp], (EResource**)&m_rtextureList[crp]))
            {
                continue;
            }

            for (int undo = crp - 1; undo >= 0; undo--)
            {
                if (pShader->m_sd.rp[undo].pTexture)
                {
                    m_rtextureList[undo]->DelRef();
                    m_rtextureList[undo] = NULL;
                }
            }
            return false;
        }

        for (int crp = 0; crp < pShader->m_sd.nRenderPasses; crp++)
        {
            if (pShader->m_sd.rp[crp].pTexture)
            {
                GetShader()->SetTexture(m_rtextureList[crp]->m_pTexture, crp);
            }
        }
    }

    return true;
}

void ERShader::CreateEShaderForTexture(ETexture* pTexture)
{
    static unsigned int nNextID = 1;

    if (m_rtextureList.GetSize())
    {
        if (m_rtextureList[0])
        {
            m_rtextureList[0]->DelRef();
        }
        m_rtextureList[0] = NULL;
        m_rtextureIdList[0] = 0;
    }

    if (IsManaged())
    {
        Detach();
    }

    EShaderDef sd;
    sd.nRenderPasses = 1;
    sd.shaderFlags = E_SHADER_NOSHADOW | E_SHADER_UNKNOWN1;
    sd.geometryModes = 0;
    sd.rp[0].pTexture = pTexture;
    sd.rp[0].blendSettings = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
    sd.rp[0].passFlags = 0;
    sd.rp[0].rasterModes |= E_RASTER_ALPHABLEND;

    EShader* pCustomShdr = _pGfx->CreateShader(sd);
    m_pShader = pCustomShdr;

    if (!m_rtextureList.GetSize())
    {
        m_rtextureList.SetSize(1, 0);
        m_rtextureIdList.SetSize(1, 0);
    }

    m_rtextureList[0] = new ERTexture;
    m_rtextureList[0]->SetResId(nNextID++);
    if (pTexture)
    {
        m_rtextureList[0]->SetResSize(pTexture->GetBitsPerImagePixel() / 8 * pTexture->GetXSize() *
                                          pTexture->GetYSize() +
                                      pTexture->m_textureDef.bitsPerPaletteEntry / 8 * pTexture->GetPaletteSize());
    }
    m_rtextureList[0]->m_pTexture = pTexture;
    m_rtextureIdList[0] = m_rtextureList[0]->GetResId();
}

void ERShader::Refresh(EFile* pFile)
{
    if (pFile)
    {
        Load(*pFile);
    }
}

void ERShader::Load(EFile& s)
{
    Deallocate();
    EShaderDef sd;
    DoLoad(s, sd);

    if (sd.nRenderPasses > 1 && sd.rp[1].textureGen == E_TEXGEN_REFLECTION)
    {
        sd.rp.SetSize(1, 0);
        sd.nRenderPasses = 1;
    }

    if (!(m_shaderFlags & E_RSHADER_MULTISHADER))
    {
        m_pShader = _pGfx->CreateShader(sd);
    }
}

static inline ERShader* CopyShader(const ERShader* pShader) { return (ERShader*)pShader->CreateCopy(); }

ERShader* ERShader::Clone(unsigned int newResId)
{
    if (!GetNumRefs() || m_pIncomingResShader || m_incomingShaderId || !newResId || newResId == GetResId())
    {
        return NULL;
    }
    if (_shaderman.IsLoaded(newResId))
    {
        return NULL;
    }

    ERShader* pNew = CopyShader(this);
    if (!pNew)
    {
        return NULL;
    }

    pNew->SetResId(newResId);
    pNew->SetResSize(GetResSize());
    pNew->m_pShader = NULL;
    pNew->m_pCurrentShader = NULL;
    pNew->m_pIncomingResShader = NULL;
    pNew->m_multiTextureCount = m_multiTextureCount;
    memcpy(&pNew->m_multisi, &m_multisi, sizeof(pNew->m_multisi));
    pNew->m_currentGraphicsState = m_currentGraphicsState;
    pNew->m_pUpdate = NULL;
    pNew->m_shaderFlags = m_shaderFlags;
    pNew->m_incomingShaderId = 0;
    pNew->m_timeSinceLastUpdate = 0.0f;
    pNew->m_curStateIdx = m_curStateIdx;
    pNew->m_lastStateIdx = m_lastStateIdx;
    pNew->m_hours = m_hours;
    pNew->m_minutes = m_minutes;
    pNew->m_pInterpParams = NULL;
    pNew->m_prtextureList = NULL;
    pNew->m_multiTextureIdList = NULL;

    unsigned int i;
    if (pNew->IsMultiShader())
    {
        pNew->m_multisi.shaderStateIdxList = NULL;
        pNew->m_multisi.shaderIdList = NULL;
        pNew->m_multisi.Allocate();
        memcpy(pNew->m_multisi.shaderStateIdxList, m_multisi.shaderStateIdxList, m_multisi.shaderCount);
        memcpy(pNew->m_multisi.shaderIdList, m_multisi.shaderIdList,
               m_multisi.shaderCount * sizeof(*pNew->m_multisi.shaderIdList));

        if (m_pCurrentShader)
        {
            // POTENTIAL RETAIL BUG: pNew->m_pCurrentShader stays NULL
            m_pCurrentShader->AddRef();
        }

        if (m_pInterpParams)
        {
            pNew->m_pInterpParams = new ShaderInterpolationParams(m_pInterpParams->blendFix.GetSize());
            // POTENTIAL RETAIL BUG: leaks the new params
            pNew->m_pInterpParams = m_pInterpParams;
        }
    }
    else
    {
        pNew->m_pShader = GetShader()->Clone();
        if (pNew->IsMultiTextureShader())
        {
            if (pNew->m_multiTextureCount)
            {
                pNew->m_multiTextureIdList =
                    (unsigned int*)_shaderman.Alloc(pNew->m_multiTextureCount * sizeof(*pNew->m_multiTextureIdList), 8);
                memcpy(pNew->m_multiTextureIdList, m_multiTextureIdList,
                       pNew->m_multiTextureCount * sizeof(*pNew->m_multiTextureIdList));

                pNew->m_prtextureList =
                    (ERTexture**)_shaderman.Alloc(pNew->m_multiTextureCount * sizeof(*pNew->m_prtextureList), 8);
                memcpy(pNew->m_prtextureList, m_prtextureList,
                       pNew->m_multiTextureCount * sizeof(*pNew->m_prtextureList));

                EShaderRenderPassDef* rp = &pNew->GetShader()->m_sd.rp[0];
                rp->ppTextureList = (ETexture**)_shaderman.Alloc(rp->textureCount * sizeof(*rp->ppTextureList), 8);
                for (i = 0; i < pNew->m_multiTextureCount; i++)
                {
                    pNew->m_prtextureList[i]->AddRef();
                    rp->ppTextureList[i] = pNew->m_prtextureList[i]->m_pTexture;
                }

                if (rp->sequenceCount)
                {
                    rp->sequenceIdxList = (unsigned char*)_shaderman.Alloc(rp->sequenceCount, 8);
                    for (i = 0; i < rp->sequenceCount; i++)
                    {
                        rp->sequenceIdxList[i] = GetShader()->m_sd.rp[0].sequenceIdxList[i];
                    }
                }
                else
                {
                    rp->sequenceIdxList = NULL;
                }
            }
        }
        else
        {
            EShader* pShader = pNew->GetShader();
            pNew->m_rtextureList.SetSize(pShader->m_sd.nRenderPasses, 0);
            pNew->m_rtextureIdList.SetSize(pShader->m_sd.nRenderPasses, 0);
            for (i = 0; i < pShader->m_sd.nRenderPasses; i++)
            {
                pNew->m_rtextureIdList[i] = m_rtextureIdList[i];
                if (!m_rtextureList[i])
                {
                    continue;
                }

                pNew->m_rtextureList[i] = m_rtextureList[i];
                pNew->m_rtextureList[i]->AddRef();
                pShader->m_sd.rp[i].pTexture = pNew->m_rtextureList[i]->m_pTexture;
            }
        }
    }

    if (pNew->IsMultiShader())
    {
        pNew->AddToUpdateList();
    }

    return pNew;
}

void ERShader::SetDefaultShaderState(int state) { m_defaultShaderState = state; }

void ERShader::DoLoadMultiShader(char* ptr, EShaderDef& sd)
{
    unsigned char mulShaderType;
    int i;

    m_shaderFlags |= E_RSHADER_MULTISHADER;
    memcpy(&mulShaderType, ptr, sizeof(mulShaderType));
    m_multisi.type = (TMultiShaderDef)mulShaderType;
    switch (m_multisi.type)
    {
        case kWeather:
            m_shaderFlags |= E_RSHADER_WEATHER;
            break;
        case kTimeOfDay:
            m_shaderFlags |= E_RSHADER_TIMEOFDAY;
            break;
        case kObjectSpecific:
            m_shaderFlags |= E_RSHADER_OBJECTSPECIFIC;
            break;
    }

    memcpy(&m_multisi.blendInDuration, ptr + sizeof(mulShaderType), sizeof(m_multisi.blendInDuration));
    memcpy(&m_multisi.shaderCount, ptr + sizeof(mulShaderType) + sizeof(m_multisi.blendInDuration),
           sizeof(m_multisi.shaderCount));
    ptr += sizeof(mulShaderType) + sizeof(m_multisi.blendInDuration) + sizeof(m_multisi.shaderCount);

    m_multisi.Allocate();
    for (i = 0; i < m_multisi.shaderCount; i++)
    {
        memcpy(&m_multisi.shaderStateIdxList[i], ptr, sizeof(m_multisi.shaderStateIdxList[i]));
        ptr += sizeof(m_multisi.shaderStateIdxList[i]);
    }
    for (i = 0; i < m_multisi.shaderCount; i++)
    {
        memcpy(&m_multisi.shaderIdList[i], ptr, sizeof(m_multisi.shaderIdList[i]));
        ptr += sizeof(m_multisi.shaderIdList[i]);
    }

    if (m_multisi.shaderCount)
    {
        for (int i = 0; i < m_multisi.shaderCount - 1; i++)
        {
            for (int j = i + 1; j < m_multisi.shaderCount; j++)
            {
                if (m_multisi.shaderStateIdxList[i] <= m_multisi.shaderStateIdxList[j])
                {
                    continue;
                }

                unsigned char tmpState = m_multisi.shaderStateIdxList[i];
                unsigned int tmpShaderId = m_multisi.shaderIdList[i];
                m_multisi.shaderStateIdxList[i] = m_multisi.shaderStateIdxList[j];
                m_multisi.shaderIdList[i] = m_multisi.shaderIdList[j];
                m_multisi.shaderStateIdxList[j] = tmpState;
                m_multisi.shaderIdList[j] = tmpShaderId;
            }
        }
    }

    if (m_multisi.shaderCount)
    {
        if (_localizationShaders)
        {
            unsigned int i;
            for (i = 0; i < _localizationShadersCount; i++)
            {
                if (_localizationShaders[i] == GetResId())
                {
                    break;
                }
            }
            if (i == _localizationShadersCount)
            {
                SetCurrentShaderForState(m_multisi.shaderStateIdxList[0]);
            }
            else
            {
                SetCurrentShaderForState(m_multisi.shaderStateIdxList[kLocalizedStateIdx]);
            }
        }
        else if (m_defaultShaderState < m_multisi.shaderCount)
        {
            SetCurrentShaderForState(m_multisi.shaderStateIdxList[m_defaultShaderState]);
        }
        else
        {
            SetCurrentShaderForState(m_multisi.shaderStateIdxList[0]);
        }

        sd = *GetShader()->GetShaderDef();
    }

    AddToUpdateList();
}

#pragma auto_inline off
bool ERShader::SetCurrentShaderForState(unsigned char state)
{
    if (!(m_shaderFlags & E_RSHADER_MULTISHADER))
    {
        return false;
    }

    int i;
    for (i = 0; i < m_multisi.shaderCount; i++)
    {
        if (state == m_multisi.shaderStateIdxList[i])
        {
            break;
        }
    }
    if (i == m_multisi.shaderCount)
    {
        return false;
    }

    DeallocateIncomingShader();
    m_curStateIdx = i;
    m_currentGraphicsState = m_multisi.shaderStateIdxList[i];
    ChangeCurrentShader(_shaderman.AddRef(m_multisi.shaderIdList[i], NULL, 0));
    return true;
}
#pragma auto_inline reset

void ERShader::ChangeCurrentShader(ERShader* pRShader)
{
    if (!pRShader)
    {
        return;
    }

    if (m_pCurrentShader)
    {
        _shaderman.DelRef(m_pCurrentShader, EResourceManager::ENABLE_CACHING);
        m_pCurrentShader = NULL;
    }
    m_pCurrentShader = pRShader;
    m_pShader = NULL;

    m_rtextureList.SetSize(GetShader()->m_sd.nRenderPasses, 0);
    m_rtextureIdList.SetSize(GetShader()->m_sd.nRenderPasses, 0);
    for (unsigned int crp = 0; crp < GetShader()->m_sd.nRenderPasses; crp++)
    {
        m_rtextureList[crp] = pRShader->m_rtextureList[crp];
        if (m_rtextureList[crp])
        {
            m_rtextureIdList[crp] = m_rtextureList[crp]->GetResId();
        }
    }

    m_multiTextureCount = pRShader->m_multiTextureCount;
    m_prtextureList = pRShader->m_prtextureList;
    m_multiTextureIdList = pRShader->m_multiTextureIdList;
}

unsigned int ERShader::GetMultiShaderStateID(int state)
{
    if (!(m_shaderFlags & E_RSHADER_MULTISHADER))
    {
        return 0;
    }

    int i;
    for (i = 0; i < m_multisi.shaderCount; i++)
    {
        if ((unsigned char)state == m_multisi.shaderStateIdxList[i])
        {
            break;
        }
    }
    if (i == m_multisi.shaderCount)
    {
        return 0;
    }

    return m_multisi.shaderIdList[i];
}

bool ERShader::SetShaderASyncForState(int state)
{
    if (!IsMultiShader())
    {
        return false;
    }
    if (m_currentGraphicsState == (unsigned char)state)
    {
        return true;
    }
    if (m_shaderFlags & E_RSHADER_STATECHANGEPENDING)
    {
        return false;
    }

    int i;
    for (i = 0; i < m_multisi.shaderCount; i++)
    {
        if ((unsigned char)state == m_multisi.shaderStateIdxList[i])
        {
            break;
        }
    }
    if (i == m_multisi.shaderCount)
    {
        return false;
    }

    DeallocateIncomingShader();
    m_lastStateIdx = m_curStateIdx;
    m_curStateIdx = i;
    m_shaderFlags |= E_RSHADER_STATECHANGEPENDING;
    m_incomingShaderId = m_multisi.shaderIdList[i];
    _shaderman.AddRefAsync(m_incomingShaderId);
    return true;
}

void ERShader::DoLoad(EFile& s, EShaderDef& sd)
{
    EDataHeader resourceHeader;
    resourceHeader.Read(s, 'SHDR', kShaderVersionMin, kShaderVersionMax);
    bool isMultiShader = false;
    SetResSize(resourceHeader.m_nSize);
    E_ASSERT(resourceHeader.GetName());
    if (resourceHeader.m_reserved && resourceHeader.m_reserved == kHeaderMultiShader)
    {
        isMultiShader = true;
    }

    if (resourceHeader.m_nVersion != _shaderVersion)
    {
        _shaderVersion = resourceHeader.m_nVersion;
    }

    char* buffer = (char*)MainHeap()->MallocWrapper(resourceHeader.m_nSize, 0);
    s.Read(buffer, resourceHeader.m_nSize);
    char* ptr = buffer;
    unsigned int textureId;

    if (isMultiShader)
    {
        DoLoadMultiShader(buffer, sd);
        MainHeap()->Free(buffer);
        return;
    }

    m_shaderFlags &= ~E_RSHADER_MULTISHADER;
    if (resourceHeader.m_nVersion >= kShaderVersionShedData)
    {
        ptr = CopyShedData(sd, buffer);
    }

    if (_shaderVersion < kShaderVersionSortModes)
    {
        unsigned int sortMode =
            sd.shaderFlags & (E_SHADER_SORT_SKYDOME | E_SHADER_SORT_UNKNOWN10 | E_SHADER_SORT_FLOOR |
                              E_SHADER_SORT_UNKNOWN12 | E_SHADER_SORT_DEFAULT);
        if (sortMode == 0)
        {
            sd.shaderFlags |= E_SHADER_SORT_DEFAULT;
        }
        else if (sortMode & E_SHADER_SORT_SKYDOME)
        {
            sd.shaderFlags &= ~E_SHADER_SORT_SKYDOME;
            sd.shaderFlags |= E_SHADER_SORT_UNKNOWN10;
        }
        else if (sortMode & E_SHADER_SORT_UNKNOWN10)
        {
            sd.shaderFlags &= ~E_SHADER_SORT_UNKNOWN10;
            sd.shaderFlags |= E_SHADER_SORT_FLOOR;
        }
        else if (sortMode & E_SHADER_SORT_FLOOR)
        {
            sd.shaderFlags &= ~E_SHADER_SORT_FLOOR;
            sd.shaderFlags |= E_SHADER_SORT_UNKNOWN12;
        }
        else if (sortMode & E_SHADER_SORT_UNKNOWN12)
        {
            sd.shaderFlags &= ~E_SHADER_SORT_UNKNOWN12;
            sd.shaderFlags |= E_SHADER_SORT_UNKNOWN14;
        }
        else if (sortMode & E_SHADER_SORT_DEFAULT)
        {
            sd.shaderFlags &= ~E_SHADER_SORT_DEFAULT;
            sd.shaderFlags |= E_SHADER_SORT_SKYDOME;
        }
    }

    if (!(sd.shaderFlags & E_SHADER_SORT_MASK))
    {
        sd.shaderFlags |= E_SHADER_SORT_DEFAULT;
    }

    m_rtextureList.SetSize(sd.nRenderPasses, 0);
    m_rtextureIdList.SetSize(sd.nRenderPasses, 0);
    for (int crp = 0; crp < sd.nRenderPasses; crp++)
    {
        m_rtextureList[crp] = NULL;
        m_rtextureIdList[crp] = 0;
    }

    for (int c = 0; c < sd.nRenderPasses; c++)
    {
        if (!(sd.rp[c].rasterModes & E_RASTER_ALPHABLEND))
        {
            sd.rp[c].blendSettings = E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC);
        }
        else if (sd.rp[c].blendSettings == E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST) &&
                 sd.rp[c].blendFix > 0x7F)
        {
            sd.rp[c].blendFix = 0x7F;
        }
    }

    if (resourceHeader.m_nVersion >= kShaderVersionMultiTexture && (sd.shaderFlags & E_SHADER_MULTITEXTURE))
    {
        int textureCount = sd.rp[0].textureCount;
        if (textureCount > 0)
        {
            sd.rp[0].ppTextureList = (ETexture**)_shaderman.Alloc(textureCount * sizeof(*sd.rp[0].ppTextureList), 8);
            memcpy(sd.rp[0].ppTextureList, ptr, textureCount * sizeof(*sd.rp[0].ppTextureList));
            ptr += textureCount * sizeof(*sd.rp[0].ppTextureList);

            m_prtextureList = (ERTexture**)_shaderman.Alloc(textureCount * sizeof(*m_prtextureList), 8);
            memset(m_prtextureList, 0, textureCount * sizeof(*m_prtextureList));
            m_multiTextureIdList = (unsigned int*)_shaderman.Alloc(textureCount * sizeof(*m_multiTextureIdList), 8);
            memset(m_multiTextureIdList, 0, textureCount * sizeof(*m_multiTextureIdList));
            m_multiTextureCount = textureCount;
        }

        EShaderRenderPassDef* rp0 = &sd.rp[0];
        for (int i = 0; i < textureCount; i++)
        {
            textureId = ((unsigned int*)rp0->ppTextureList)[i];
            if (textureId)
            {
                m_multiTextureIdList[i] = textureId;
                ((unsigned int*)rp0->ppTextureList)[i] = 1;
            }
            else
            {
                ((unsigned int*)rp0->ppTextureList)[i] = 0;
            }
        }

        if (sd.rp[0].sequenceCount)
        {
            sd.rp[0].sequenceIdxList = (unsigned char*)_shaderman.Alloc(sd.rp[0].sequenceCount, 8);
            memcpy(sd.rp[0].sequenceIdxList, ptr, sd.rp[0].sequenceCount);
        }
    }
    else
    {
        for (int crp = 0; crp < sd.nRenderPasses; crp++)
        {
            EShaderRenderPassDef* rpd = &sd.rp[crp];
            textureId = (unsigned int)rpd->pTexture;
            if (textureId)
            {
                m_rtextureIdList[crp] = textureId;
                rpd->pTexture = (ETexture*)1;
            }
            else
            {
                rpd->pTexture = NULL;
            }
        }
    }
    MainHeap()->Free(buffer);

    bool needTransform = false;
    for (int crp = 0; crp < sd.nRenderPasses; crp++)
    {
        EShaderRenderPassDef* rpd = sd.rp + crp;
        if (rpd->vScrollSpeed.x != 0.0f || rpd->vScrollSpeed.y != 0.0f)
        {
            sd.shaderFlags |= E_SHADER_SCROLL;
            rpd->passFlags |= E_PASS_SCROLL;
            if (rpd->textureGen == E_TEXGEN_UV0)
            {
                rpd->textureGen = E_TEXGEN_UV0_TRANSFORMED;
            }
            else if (rpd->textureGen == E_TEXGEN_UV1)
            {
                rpd->textureGen = E_TEXGEN_UV1_TRANSFORMED;
            }
        }

        if (rpd->textureGen == E_TEXGEN_POSITION || rpd->textureGen == E_TEXGEN_UV0_TRANSFORMED ||
            rpd->textureGen == E_TEXGEN_UV1_TRANSFORMED)
        {
            needTransform = true;
        }
    }
    if (needTransform)
    {
        sd.shaderFlags |= E_SHADER_TEXTURETRANSFORM;
    }

    if (sd.shaderFlags & E_SHADER_MULTITEXTURE)
    {
        for (unsigned char i = 0; i < m_multiTextureCount; i++)
        {
            if (!sd.rp[0].ppTextureList[i])
            {
                continue;
            }

            m_prtextureList[i] = _textureman.AddRef(m_multiTextureIdList[i], NULL, 0);
            if (m_prtextureList[i])
            {
                sd.rp[0].ppTextureList[i] = m_prtextureList[i]->m_pTexture;
            }
        }
    }
    else
    {
        for (int crp = 0; crp < sd.nRenderPasses; crp++)
        {
            if (!sd.rp[crp].pTexture)
            {
                continue;
            }

            m_rtextureList[crp] = _textureman.AddRef(m_rtextureIdList[crp], NULL, 0);
            if (m_rtextureList[crp])
            {
                sd.rp[crp].pTexture = m_rtextureList[crp]->m_pTexture;
            }
            else
            {
                sd.rp[crp].pTexture = NULL;
            }
        }
    }

    for (int i = 0; i < sd.nRenderPasses; i++)
    {
        sd.rp[i].blendFix = sd.rp[i].blendFix * 2 < 0xFF ? sd.rp[i].blendFix * 2 : 0xFF;
    }
}

char* ERShader::CopyShedData(EShaderDef& sd, char* ptr)
{
    float unused2;
    char unused1[12];

    memcpy(&sd.nRenderPasses, ptr, sizeof(sd.nRenderPasses));
    ptr += sizeof(sd.nRenderPasses);
    memcpy(&sd.sortOffset, ptr, sizeof(sd.sortOffset));
    ptr += sizeof(sd.sortOffset);
    memcpy(&sd.shaderFlags, ptr, sizeof(sd.shaderFlags));
    ptr += sizeof(sd.shaderFlags);
    memcpy(&sd.geometryModes, ptr, sizeof(sd.geometryModes));
    ptr += sizeof(sd.geometryModes);
    memcpy(&sd.mat.vDiffuseColor, ptr, sizeof(sd.mat.vDiffuseColor));
    ptr += sizeof(sd.mat.vDiffuseColor);
    memcpy(&sd.mat.vAmbientColor, ptr, sizeof(sd.mat.vAmbientColor));
    ptr += sizeof(sd.mat.vAmbientColor);
    memcpy(unused1, ptr, sizeof(unused1));
    ptr += sizeof(unused1);
    memcpy(&unused2, ptr, sizeof(unused2));
    ptr += sizeof(unused2);

    sd.rp.SetSize(sd.nRenderPasses, 0);
    for (unsigned int i = 0; i < sd.nRenderPasses; i++)
    {
        memcpy(&sd.rp[i].pTexture, ptr, sizeof(sd.rp[i].pTexture));
        memcpy(&sd.rp[i].rasterModes, ptr + 4, sizeof(sd.rp[i].rasterModes));
        memcpy(&sd.rp[i].passFlags, ptr + 6, sizeof(sd.rp[i].passFlags));
        memcpy(&sd.rp[i].alphaTestThreshold, ptr + 7, sizeof(sd.rp[i].alphaTestThreshold));
        memcpy(&sd.rp[i].mipmapShift, ptr + 11, sizeof(sd.rp[i].mipmapShift));
        memcpy(&sd.rp[i].blendSettings, ptr + 15, sizeof(sd.rp[i].blendSettings));
        memcpy(&sd.rp[i].blendFix, ptr + 16, sizeof(sd.rp[i].blendFix));
        memcpy(&sd.rp[i].combine, ptr + 17, sizeof(sd.rp[i].combine));
        memcpy(&sd.rp[i].textureGen, ptr + 18, sizeof(sd.rp[i].textureGen));
        memcpy(&sd.rp[i].projection, ptr + 19, sizeof(sd.rp[i].projection));
        memcpy(&sd.rp[i].textureCount, ptr + 20, sizeof(sd.rp[i].textureCount));
        memcpy(&sd.rp[i].framesPerTexture, ptr + 21, sizeof(sd.rp[i].framesPerTexture));
        memcpy(&sd.rp[i].sequenceCount, ptr + 22, sizeof(sd.rp[i].sequenceCount));
        memcpy(&sd.rp[i].vScrollSpeed, ptr + 24, sizeof(sd.rp[i].vScrollSpeed));
        memcpy(&sd.rp[i].vUVScale, ptr + 32, sizeof(sd.rp[i].vUVScale));
        memcpy(&sd.rp[i].vUVOffset, ptr + 40, sizeof(sd.rp[i].vUVOffset));
        ptr += 48;

        sd.rp[i].ppTextureList = NULL;
        sd.rp[i].sequenceIdxList = NULL;
    }

    return ptr;
}

void ERShader::AddToUpdateList()
{
    if (m_pUpdate)
    {
        return;
    }

    m_pUpdate = new ERShaderUpdate;
    m_pUpdate->pRShader = this;
    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);
    s_updateList.AddTail(m_pUpdate);
    UpdateListMutex()->Release();
}

void ERShader::RemoveFromUpdateList()
{
    if (!m_pUpdate)
    {
        return;
    }

    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);
    s_updateList.Remove(m_pUpdate);
    UpdateListMutex()->Release();
    _shaderman.Free(m_pUpdate);
    m_pUpdate = NULL;
}

void ERShader::Update(float deltaTime, int hr, int minute, int weather)
{
    if (!IsMultiShader())
    {
        return;
    }

    m_hours = hr;
    m_minutes = minute;

    if (m_shaderFlags & E_RSHADER_STATECHANGEPENDING)
    {
        m_pIncomingResShader = (ERShader*)_shaderman.GetRef(m_incomingShaderId);
        if (!m_pIncomingResShader)
        {
            return;
        }

        m_shaderFlags &= ~E_RSHADER_STATECHANGEPENDING;
        m_incomingShaderId = 0;
        m_currentGraphicsState = m_multisi.shaderStateIdxList[m_curStateIdx];

        if (m_pIncomingResShader->IsMultiTextureShader() || !HasCommonTexture(m_pIncomingResShader, m_pCurrentShader) ||
            m_multisi.blendInDuration == 0.0f)
        {
            ChangeCurrentShader(m_pIncomingResShader);
            m_pIncomingResShader = NULL;
        }
        else
        {
            m_timeSinceLastUpdate = 0.0f;
            m_shaderFlags |= E_RSHADER_INTERPOLATING;
            m_pInterpParams = new ShaderInterpolationParams(GetShader());
            InterpolateShaders(0.0f);
        }
    }
    else if (m_shaderFlags & E_RSHADER_INTERPOLATING)
    {
        InterpolateShaders(deltaTime);
    }
    else if (m_shaderFlags & E_RSHADER_TIMEOFDAY)
    {
        UpdateTimeOfDayShader();
    }
    else if (m_shaderFlags & E_RSHADER_WEATHER)
    {
        UpdateWeatherShader(weather);
    }
}

bool ERShader::HasCommonTexture(ERShader* pA, ERShader* pB)
{
    if (!pA || !pB)
    {
        return false;
    }
    if (pB->IsMultiTextureShader())
    {
        return false;
    }
    if (pA->GetShader()->m_sd.nRenderPasses != pB->GetShader()->m_sd.nRenderPasses)
    {
        return false;
    }

    unsigned int numRP = pA->GetShader()->m_sd.nRenderPasses;
    for (unsigned int i = 0; i < numRP; i++)
    {
        if (pA->m_rtextureIdList[i] != pB->m_rtextureIdList[i])
        {
            return false;
        }
    }

    return true;
}

void ERShader::UpdateWeatherShader(int state) { SetShaderASyncForState(state); }

void ERShader::UpdateTimeOfDayShader()
{ SetShaderASyncForState((unsigned char)(m_hours * kTimeStatesPerHour + m_minutes / kMinutesPerTimeState)); }

void ERShader::InterpolateShaders(float deltaTime)
{
    if (deltaTime == 0.0f)
    {
        return;
    }

    m_timeSinceLastUpdate += deltaTime;
    if (m_timeSinceLastUpdate >= m_multisi.blendInDuration)
    {
        BlendCurrentShader(0.0f);
        ChangeCurrentShader(m_pIncomingResShader);
        m_pIncomingResShader = NULL;
        m_shaderFlags &= ~E_RSHADER_INTERPOLATING;
        SAFE_DELETE(m_pInterpParams);
    }
    else
    {
        float ratio = m_timeSinceLastUpdate / m_multisi.blendInDuration;
        BlendCurrentShader(ratio);
    }
}

void ERShader::BlendCurrentShader(float ratio)
{
    const EShaderDef* incomingSD = m_pIncomingResShader->GetShader()->GetShaderDef();
    GetShader()->GetMaterial()->vAmbientColor =
        m_pInterpParams->mat.vAmbientColor +
        (incomingSD->mat.vAmbientColor - m_pInterpParams->mat.vAmbientColor) * ratio;
    GetShader()->GetMaterial()->vDiffuseColor =
        m_pInterpParams->mat.vDiffuseColor +
        (incomingSD->mat.vDiffuseColor - m_pInterpParams->mat.vDiffuseColor) * ratio;
    GetShader()->UpdateMaterialCoefficients();

    for (int i = 0; i < incomingSD->nRenderPasses; i++)
    {
        GetShader()->SetAlphaTestThreshold(
            m_pInterpParams->alphaTestThreshold[i] +
                ratio * (incomingSD->rp[i].alphaTestThreshold - m_pInterpParams->alphaTestThreshold[i]),
            i);
        GetShader()->m_sd.rp[i].mipmapShift =
            m_pInterpParams->mipMapShift[i] + ratio * (incomingSD->rp[i].mipmapShift - m_pInterpParams->mipMapShift[i]);
        GetShader()->m_sd.rp[i].blendFix =
            m_pInterpParams->blendFix[i] + (int)(ratio * (incomingSD->rp[i].blendFix - m_pInterpParams->blendFix[i]));
    }
}

void ERShader::UpdateAll(float deltaTime, int hr, int minute, int weather)
{
    _shaderman.m_dataMutex.Acquire(ESyncObject::kWaitForever);
    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);

    eastl::vector<ERShader*> shaderVector;
    shaderVector.reserve(s_updateList.GetSize());
    for (ERShaderUpdate* psu = s_updateList.Head(); psu; psu = psu->pNext)
    {
        if (psu->pRShader->GetNumRefs() > 0)
        {
            psu->pRShader->AddRef();
            shaderVector.push_back(psu->pRShader);
        }
    }

    UpdateListMutex()->Release();
    _shaderman.m_dataMutex.Release();

    ERShader** it;
    for (it = shaderVector.begin(); it != shaderVector.end(); it++)
    {
        (*it)->Update(deltaTime, hr, minute, weather);
    }

    for (it = shaderVector.begin(); it != shaderVector.end(); it++)
    {
        ERShader* pShader = *it;
        pShader->DelRef();
    }
}

void ERShader::InitDayNightShaders(int hr, int minute)
{
    _shaderman.m_dataMutex.Acquire(ESyncObject::kWaitForever);
    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);

    eastl::vector<ERShader*> shaderVector;
    shaderVector.reserve(s_updateList.GetSize());
    for (ERShaderUpdate* psu = s_updateList.Head(); psu; psu = psu->pNext)
    {
        psu->pRShader->AddRef();
        shaderVector.push_back(psu->pRShader);
    }

    UpdateListMutex()->Release();
    _shaderman.m_dataMutex.Release();

    ERShader** it;
    for (it = shaderVector.begin(); it != shaderVector.end(); it++)
    {
        ERShader* pShader = *it;
        if (pShader->m_shaderFlags & E_RSHADER_TIMEOFDAY)
        {
            pShader->SetDayNightShaderToClosestTime(hr, minute);
        }
    }

    for (it = shaderVector.begin(); it != shaderVector.end(); it++)
    {
        ERShader* pShader = *it;
        pShader->DelRef();
    }
}

void ERShader::SetDayNightShaderToClosestTime(int hr, int minute)
{
    unsigned char timeStateId = hr * kTimeStatesPerHour + minute / kMinutesPerTimeState;
    int i;
    int idx = 0;
    for (i = 0; i < m_multisi.shaderCount; i++)
    {
        if (m_multisi.shaderStateIdxList[i] > timeStateId)
        {
            break;
        }
        idx = i;
    }

    // POTENTIAL RETAIL BUG: never picks the last state
    if (i != m_multisi.shaderCount)
    {
        SetCurrentShaderForState(m_multisi.shaderStateIdxList[idx]);
    }
}

#pragma auto_inline off
void ERShader::ReplaceTexture(ERTexture* pT, int iRenderPass)
{
    if (IsMultiShader())
    {
        m_pCurrentShader->ReplaceTexture(pT, iRenderPass);
        return;
    }
    if (IsMultiTextureShader())
    {
        return;
    }

    if (m_rtextureList[iRenderPass] && m_rtextureIdList[iRenderPass])
    {
        m_rtextureList[iRenderPass]->DelRef();
        m_rtextureList[iRenderPass] = NULL;
    }

    m_rtextureList[iRenderPass] = pT;
    m_rtextureList[iRenderPass]->AddRef();
    m_rtextureIdList[iRenderPass] = m_rtextureList[iRenderPass]->GetResId();
    GetShader()->SetTexture(pT->m_pTexture, iRenderPass);
}
#pragma auto_inline reset

#pragma auto_inline off
void ERShader::SwapTexture(ERTexture* pT, int iRenderPass)
{
    if (IsMultiShader())
    {
        m_pCurrentShader->SwapTexture(pT, iRenderPass);
        return;
    }
    if (IsMultiTextureShader())
    {
        return;
    }

    if (m_rtextureList[iRenderPass])
    {
        m_rtextureList[iRenderPass]->DelRef();
    }

    m_rtextureList[iRenderPass] = pT;
    m_rtextureIdList[iRenderPass] = m_rtextureList[iRenderPass]->GetResId();
    GetShader()->SetTexture(pT->m_pTexture, iRenderPass);
}
#pragma auto_inline reset
