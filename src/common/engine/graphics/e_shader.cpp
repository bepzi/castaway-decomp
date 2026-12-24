#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_rc.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcshader.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2shader.h"
#endif
#include "common/base/core/e_mutex.h"
#include "common/engine/graphics/eshaderupdate.h"

DepthFade g_depthFade;
TLinkedList<EShaderUpdate, offsetof(EShaderUpdate, pLast), offsetof(EShaderUpdate, pNext)> EShader::m_updateList;
EMutex EShader::m_updateListMutex;
EShader* EShader::m_gLastShaderSet;

EShader::EShader() : m_pUpdate(NULL), m_textureIdx(0), m_textureSeqIdx(0), m_framesElapsedSinceLastTextureChange(0)
{ m_validsig = kLiveObjectSig; }

EShader::~EShader()
{
    RemoveFromUpdateList();
    m_validsig = kDeadObjectSig;
}

bool EShader::Create(EShaderDef& sd)
{
    m_sd = sd;
    if ((m_sd.shaderFlags & E_SHADER_SCROLL) || (m_sd.shaderFlags & E_SHADER_MULTITEXTURE))
    {
        AddToUpdateList();
    }
    return true;
}

EShader* EShader::Clone()
{
    EShader* pClone = _pGfx->CreateShader(m_sd);
    if (pClone == NULL)
    {
        return NULL;
    }
    pClone->m_validsig = m_validsig;
    pClone->m_textureIdx = m_textureIdx;
    pClone->m_textureSeqIdx = m_textureSeqIdx;
    pClone->m_framesElapsedSinceLastTextureChange = m_framesElapsedSinceLastTextureChange;
    return pClone;
}

static inline EMutex* UpdateListMutex() { return &EShader::m_updateListMutex; }

void EShader::AddToUpdateList()
{
    if (m_pUpdate)
    {
        return;
    }

    EShaderUpdate* pUpdate = ::new (_shaderman.Alloc(sizeof(EShaderUpdate), 8)) EShaderUpdate;
    m_pUpdate = pUpdate;
    pUpdate->pShader = this;

    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);
    m_updateList.AddTail(m_pUpdate);
    UpdateListMutex()->Release();
}

void EShader::RemoveFromUpdateList()
{
    if (!m_pUpdate)
    {
        return;
    }

    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);
    m_updateList.Remove(m_pUpdate);
    UpdateListMutex()->Release();

    _shaderman.Free(m_pUpdate);
    m_pUpdate = NULL;
}

void EShader::UpdateAll(float deltaTime)
{
    UpdateListMutex()->Acquire(ESyncObject::kWaitForever);
    EShaderUpdate* psu = m_updateList.Head();
    while (psu)
    {
        psu->pShader->Update(deltaTime);
        psu = psu->pNext;
    }
    UpdateListMutex()->Release();
}

void EShader::Update(float deltaTime)
{
    if ((m_sd.shaderFlags & E_SHADER_MULTITEXTURE) && !(m_sd.shaderFlags & E_SHADER_MULTITEXTURE_STATIC))
    {
        EShaderRenderPassDef& rp = m_sd.rp[0];
        if (rp.framesPerTexture && rp.sequenceCount)
        {
            if (deltaTime > 0.0f)
            {
                m_framesElapsedSinceLastTextureChange++;
            }
            if (m_framesElapsedSinceLastTextureChange >= rp.framesPerTexture)
            {
                m_framesElapsedSinceLastTextureChange = 0;
                m_textureSeqIdx = (m_textureSeqIdx + 1) % rp.sequenceCount;
            }
            if (rp.sequenceIdxList)
            {
                m_textureIdx = rp.sequenceIdxList[m_textureSeqIdx];
            }
        }
    }

    if (m_sd.shaderFlags & E_SHADER_SCROLL)
    {
        for (int d = 0; d < m_sd.nRenderPasses; d++)
        {
            EShaderRenderPassDef& rp = m_sd.rp[d];
            if (!(rp.passFlags & E_PASS_SCROLL))
            {
                continue;
            }

            m_pUpdate->vScrollPos[d] += deltaTime * rp.vScrollSpeed;
            while (m_pUpdate->vScrollPos[d].x > 1.0f)
            {
                m_pUpdate->vScrollPos[d].x -= 1.0f;
            }
            while (m_pUpdate->vScrollPos[d].x < -1.0f)
            {
                m_pUpdate->vScrollPos[d].x += 1.0f;
            }
            while (m_pUpdate->vScrollPos[d].y > 1.0f)
            {
                m_pUpdate->vScrollPos[d].y -= 1.0f;
            }
            while (m_pUpdate->vScrollPos[d].y < -1.0f)
            {
                m_pUpdate->vScrollPos[d].y += 1.0f;
            }
        }
    }
}

void EShader::ChangeMaterial(EMaterial& mat)
{
    m_sd.mat = mat;
    UpdateMaterialCoefficients();
}

bool EShader::HasAlphaTest() const
{
    for (int i = 0; i < m_sd.nRenderPasses; i++)
    {
        if (m_sd.rp[i].passFlags & E_PASS_ALPHATEST)
        {
            return true;
        }
    }
    return false;
}

ETexture* EShader::GetTexture(int i) const
{
    if (m_sd.shaderFlags & E_SHADER_MULTITEXTURE)
    {
        if (m_sd.rp[0].textureCount && m_sd.rp[0].ppTextureList)
        {
            return m_sd.rp[0].ppTextureList[m_textureIdx];
        }
    }
    else
    {
        return m_sd.rp[i].pTexture;
    }
    return NULL;
}

bool EShader::ReplaceTexture(ETexture* pOldTexture, ETexture* pNewTexture)
{
    bool replaced = false;
    if (m_sd.shaderFlags & E_SHADER_MULTITEXTURE)
    {
        for (int i = 0; i < m_sd.rp[0].textureCount; i++)
        {
            if (m_sd.rp[0].ppTextureList[i] == pOldTexture)
            {
                m_sd.rp[0].ppTextureList[i] = pNewTexture;
                replaced = true;
            }
        }
    }
    else
    {
        for (int i = 0; i < m_sd.nRenderPasses; i++)
        {
            if (m_sd.rp[i].pTexture == pOldTexture)
            {
                m_sd.rp[i].pTexture = pNewTexture;
                replaced = true;
            }
        }
    }
    return replaced;
}

void EShader::Validate()
{
    if (m_sd.shaderFlags & E_SHADER_MULTITEXTURE)
    {
        int textureCount = m_sd.rp[0].textureCount;
        if (textureCount <= 0)
        {
            return;
        }

        for (int i = 0; i < textureCount; i++)
        {
            if (m_sd.rp[0].ppTextureList[i])
            {
                m_sd.rp[0].ppTextureList[i]->Validate();
            }
        }
    }
    else
    {
        for (int i = 0; i < m_sd.nRenderPasses; i++)
        {
            if (m_sd.rp[i].pTexture)
            {
                m_sd.rp[i].pTexture->Validate();
            }
        }
    }
}

void EShader::GetTextureTransform(int pass, EMat4& mTransform) const
{
    mTransform.Scale(1.0f);
    if (m_sd.shaderFlags & E_SHADER_TEXTURETRANSFORM)
    {
        mTransform.Translate(m_sd.rp[pass].vUVOffset.x, m_sd.rp[pass].vUVOffset.y, 0.0f);
        mTransform.PreScale(m_sd.rp[pass].vUVScale.x, m_sd.rp[pass].vUVScale.y, 1.0f);
    }
    if (m_sd.shaderFlags & E_SHADER_SCROLL)
    {
        EMat4 mScroll;
        mScroll.Translate(m_pUpdate->vScrollPos[pass].x, m_pUpdate->vScrollPos[pass].y, 0.0f);
        mTransform = mTransform * mScroll;
    }
}

void EShader::SetAlpha(float alpha)
{
    m_sd.mat.vDiffuseColor.w = alpha;
    if (alpha < 1.0f)
    {
        for (int i = 0; i < m_sd.nRenderPasses; i++)
        {
            m_sd.rp[i].rasterModes |= E_RASTER_ALPHABLEND;
            m_sd.rp[i].blendSettings = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
            m_sd.rp[i].passFlags &= ~E_PASS_ZWRITE;
        }
    }
    else
    {
        for (int i = 0; i < m_sd.nRenderPasses; i++)
        {
            m_sd.rp[i].rasterModes &= ~E_RASTER_ALPHABLEND;
            m_sd.rp[i].passFlags |= E_PASS_ZWRITE;
        }
    }
    UpdateMaterialCoefficients();
}

void EShader::SelectForShadowMask(ERC* prc) { Select(prc, 0); }

void EShader::SetShadowAlpha(float alpha)
{
#if defined(EA_PLATFORM_REVOLUTION)
    ENgcShader::SetShadowAlpha(alpha);
#elif defined(EA_PLATFORM_PS2)
    EPs2Shader::SetShadowAlpha(alpha);
#endif
}

void EShader::ClearZTest()
{
    for (unsigned int i = 0; i < m_sd.nRenderPasses; i++)
    {
        m_sd.rp[i].passFlags &= ~E_PASS_ZTEST;
    }
}
