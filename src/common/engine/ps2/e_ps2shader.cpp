#include "common/engine/ps2/e_ps2shader.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2rc.h"
#include <eestruct.h>

static const float kGsAlphaScale = 128.0f;
static const int kMaxAlphaReference = 255;
static const int kAlphaReferenceShift = 4;
static const unsigned int kAlphaTestGreaterEqual = SCE_GS_SET_TEST(1, SCE_GS_ALPHA_GEQUAL, 0, 0, 0, 0, 0, 0);
static const int kMaxShadowAlpha = 127;
static const int kDefaultShadowAlpha = 80;
static const float kProjectionScale = 0.7071f;

static const int kTextureFunctionShift = 3;
static const unsigned int kPassTextureFunctionMask = 3 << kTextureFunctionShift;
static const unsigned char kPassDepthTestAlways = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_DEPTH_ALWAYS) >> 16;
static const unsigned char kPassDepthTestGreaterEqual = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_DEPTH_GEQUAL) >> 16;

static const unsigned int kComputedGeometryModes =
    E_GEOMETRY_SECONDPASS | E_GEOMETRY_TEXTUREMATRIX0 | E_GEOMETRY_TEXTUREMATRIX1 | E_GEOMETRY_UNKNOWN15;
static const unsigned int kSecondPassGeometryModes =
    E_GEOMETRY_SECONDPASS | E_GEOMETRY_TEXTUREMATRIX0 | E_GEOMETRY_TEXTUREMATRIX1 | E_GEOMETRY_UNKNOWN11;

unsigned char EPs2Shader::s_shadowAlpha = kDefaultShadowAlpha;
unsigned short EPs2Shader::m_extraGeometryModes = 0;

static inline int GetAlphaReference(float threshold)
{
    int reference = (int)(threshold * kGsAlphaScale);
    reference = ECLAMP(reference, 0, kMaxAlphaReference);
    return reference;
}

static inline int AlphaTestAtLeast(int reference)
{ return (reference << kAlphaReferenceShift) | kAlphaTestGreaterEqual; }

EPs2Shader::EPs2Shader() {}

EPs2Shader::~EPs2Shader() {}

void EPs2Shader::InitClass() {}

bool EPs2Shader::Create(EShaderDef& sd)
{
    UnknownCreate();
    if (!EShader::Create(sd))
    {
        return false;
    }

    m_geometryModes = m_sd.geometryModes & ~kComputedGeometryModes;
    m_passes.SetSize(sd.nRenderPasses, 0);
    for (int i = 0; i < m_sd.nRenderPasses; i++)
    {
        m_passes[i].textureFunction = m_sd.rp[i].combine << kTextureFunctionShift;
        m_passes[i].blend = m_sd.rp[i].blendSettings;
        m_passes[i].depthWriteDisabled = !(m_sd.rp[i].passFlags & E_PASS_ZWRITE);
        if (m_sd.rp[i].passFlags & E_PASS_ALPHATEST)
        {
            int reference = GetAlphaReference(m_sd.rp[i].alphaTestThreshold);
            m_passes[i].alphaTest = AlphaTestAtLeast(reference);
        }
        else
        {
            m_passes[i].alphaTest = 0;
        }

        m_passes[i].depthTest = m_sd.rp[i].passFlags & E_PASS_ZTEST ? kPassDepthTestGreaterEqual : kPassDepthTestAlways;
        m_passes[i].texCoordSource = E_TCSRC_POSITION;
    }

    for (int i = 0; i < m_sd.nRenderPasses; i++)
    {
        if (i == 1)
        {
            m_geometryModes |= E_GEOMETRY_SECONDPASS;
        }

        unsigned short textureMatrixModes = 0;
        switch (i % E_MAX_RENDER_PASSES)
        {
            case 0:
                textureMatrixModes = E_GEOMETRY_TEXTUREMATRIX0 | E_GEOMETRY_TEXTURELOOKAT;
                break;
            case 1:
                textureMatrixModes = E_GEOMETRY_TEXTUREMATRIX1 | E_GEOMETRY_TEXTURELOOKAT;
                break;
        }

        switch (m_sd.rp[i].textureGen)
        {
            case E_TEXGEN_NORMAL:
                EnableEnvironmentMap(i, textureMatrixModes, E_TEXGEN_NORMAL);
                break;
            case E_TEXGEN_REFLECTION:
                EnableEnvironmentMap(i, textureMatrixModes, E_TEXGEN_REFLECTION);
                break;
        }
    }

    if ((m_sd.rp[0].passFlags & E_PASS_ALPHATEST) && GetTexture(0))
    {
        int reference = GetAlphaReference(m_sd.rp[0].alphaTestThreshold);
        m_shadowAlphaTest = AlphaTestAtLeast(reference);
    }
    else
    {
        m_shadowAlphaTest = 0;
    }

    if (m_sd.nRenderPasses > 1)
    {
        m_sd.rp[1].rasterModes |= E_RASTER_CONTEXT2;
    }

    ComputeMaterialCoefficients();
    return true;
}

void EPs2Shader::UnknownCreate() {}

inline void EPs2Shader::SelectPass(EPs2RC* pRC, int pass, int hardwarePass)
{
    pRC->m_render.mipBias[hardwarePass] = m_sd.rp[pass].mipmapShift;
    pRC->m_hardware.modes.rasterModes[hardwarePass] = m_sd.rp[pass].rasterModes;

    pRC->m_hardware.contexts[hardwarePass].tex0.fields.high &= ~kPassTextureFunctionMask;
    pRC->m_hardware.contexts[hardwarePass].tex0.fields.high |= m_passes[pass].textureFunction;
    pRC->m_hardware.contexts[hardwarePass].alpha.fields.blend = m_passes[pass].blend;
    pRC->m_hardware.contexts[hardwarePass].alpha.fields.fix = m_sd.rp[pass].blendFix;
    pRC->m_render.passes[hardwarePass].blendFix = m_sd.rp[pass].blendFix;
    if (pRC->m_hardware.contexts[hardwarePass].zBuf.fields.base || pRC->m_mode == RC_RETAINED)
    {
        pRC->m_hardware.contexts[hardwarePass].zBuf.fields.writeDisabled = m_passes[pass].depthWriteDisabled;
    }

    pRC->m_render.passes[hardwarePass].alphaTest = m_passes[pass].alphaTest;
    pRC->m_hardware.contexts[hardwarePass].test.fields.alphaTest =
        pRC->m_render.passes[hardwarePass].alphaTest | pRC->m_render.stencilTest;
    pRC->m_hardware.contexts[hardwarePass].test.fields.depthTest = m_passes[pass].depthTest;

    // POTENTIAL RETAIL BUG: indexes with the shader's pass, which can be above the last context
    if ((pRC->m_hardware.modes.rasterModes[hardwarePass] & E_RASTER_ALPHABLEND) ||
        (m_sd.rp[pass].passFlags & E_PASS_ALPHATEST))
    {
        pRC->m_hardware.contexts[pass].tex0.value |= kUseTextureAlpha;
    }
    else
    {
        pRC->m_hardware.contexts[pass].tex0.value &= ~kUseTextureAlpha;
    }

    pRC->SetMipMap(m_sd.rp[pass].mipmapShift, hardwarePass);
    pRC->m_dirtyFlags |= kDirtyPass0 << hardwarePass;

    ETexture* pTexture = GetTexture(pass);
    if (pTexture)
    {
        pRC->Texture(pTexture, hardwarePass);
    }

    if (m_sd.shaderFlags & E_SHADER_TEXTURETRANSFORM)
    {
        SelectTextureTransform(pRC, pass, hardwarePass);
    }
    else
    {
        pRC->m_hardware.modes.texCoordSources[hardwarePass] = m_passes[pass].texCoordSource;
    }
}

void EPs2Shader::Select(ERC* prc, unsigned int)
{
    if (this == m_gLastShaderSet)
    {
        return;
    }

    EPs2RC* pRC = (EPs2RC*)prc;
    m_gLastShaderSet = this;
    pRC->m_pShader = this;

    pRC->m_hardware.modes.geometryModes = m_geometryModes | m_extraGeometryModes;
    if (_ps2Gfx.m_renderOnlyFirstPass)
    {
        pRC->m_hardware.modes.geometryModes &= ~kSecondPassGeometryModes;
    }

    if (m_geometryModes & E_GEOMETRY_LIGHTING)
    {
        pRC->Unknown92(&m_vAmbientCoefficients);
    }

    if (m_sd.nRenderPasses <= E_MAX_RENDER_PASSES)
    {
        SelectAllPasses(pRC);
    }

    pRC->m_dirtyFlags |= kDirtyModes;
}

void EPs2Shader::SelectAllPasses(EPs2RC* pRC)
{
    SelectPass(pRC, 0, 0);
    if (m_geometryModes & E_GEOMETRY_SECONDPASS)
    {
        SelectPass(pRC, 1, 1);
    }
}

void EPs2Shader::SelectPasses(EPs2RC* pRC, int nPasses, int pass0, int hardwarePass0, int pass1, int hardwarePass1)
{
    if (nPasses == 1)
    {
        m_geometryModes &= ~E_GEOMETRY_SECONDPASS;
        pRC->m_hardware.modes.geometryModes = m_geometryModes;
        m_sd.rp[pass0].rasterModes &= ~E_RASTER_CONTEXT2;
    }

    SelectPass(pRC, pass0, hardwarePass0);

    if (nPasses == 2)
    {
        m_geometryModes |= E_GEOMETRY_SECONDPASS;
        pRC->m_hardware.modes.geometryModes = m_geometryModes;
        m_sd.rp[pass1].rasterModes |= E_RASTER_CONTEXT2;
        SelectPass(pRC, pass1, hardwarePass1);
    }
}

void EPs2Shader::SelectForShadowMask(ERC* prc)
{
    EPs2RC* pRC = (EPs2RC*)prc;
    if (m_shadowAlphaTest)
    {
        pRC->Texture(GetTexture(0), 0);
        pRC->m_render.passes[0].alphaTest = m_shadowAlphaTest;
        pRC->m_render.mipBias[0] = m_sd.rp[0].mipmapShift;
        pRC->m_hardware.modes.rasterModes[0] = E_RASTER_TEXTURE | E_RASTER_ALPHABLEND;
    }
    else
    {
        pRC->Texture(NULL, 0);
        pRC->m_render.passes[0].alphaTest = 0;
        pRC->m_hardware.modes.rasterModes[0] = E_RASTER_ALPHABLEND;
    }

    pRC->m_hardware.contexts[0].test.fields.alphaTest = pRC->m_render.passes[0].alphaTest | pRC->m_render.stencilTest;
    pRC->m_hardware.contexts[0].test.fields.depthTest = kPassDepthTestAlways;
    pRC->m_hardware.contexts[0].zBuf.fields.writeDisabled = true;
    pRC->m_hardware.modes.geometryModes = E_GEOMETRY_SHADOW;
    pRC->m_hardware.contexts[0].tex0.fields.high &= ~kPassTextureFunctionMask;
    pRC->m_hardware.contexts[0].alpha.fields.blend =
        E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_FIX, E_BLEND_DST);
    pRC->m_hardware.contexts[0].alpha.fields.fix = s_shadowAlpha;
    pRC->m_render.passes[0].blendFix = s_shadowAlpha;
    pRC->m_dirtyFlags |= kDirtyPass0;
    pRC->m_dirtyFlags |= kDirtyModes;
}

void EPs2Shader::SetupShadowPass(ERC* prc)
{
    EPs2RC* pRC = (EPs2RC*)prc;
    pRC->m_hardware.modes.geometryModes = E_GEOMETRY_LIGHTING;
    pRC->m_hardware.modes.rasterModes[0] = E_RASTER_TEXTURE | E_RASTER_ALPHABLEND;
    pRC->m_hardware.contexts[0].tex0.fields.high &= ~kPassTextureFunctionMask;
    pRC->m_hardware.contexts[0].test.value = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_DEPTH_GEQUAL);
    pRC->m_hardware.contexts[0].tex1.value = SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0);
    pRC->m_hardware.contexts[0].alpha.value =
        SCE_GS_SET_ALPHA(E_BLEND_ZERO, E_BLEND_SRC, E_BLENDALPHA_FIX, E_BLEND_DST, s_shadowAlpha);
    pRC->m_dirtyFlags |= kDirtyPass0 | kDirtyModes;
}

void EPs2Shader::SetShadowAlpha(float alpha)
{
    int a = (int)(alpha * kMaxShadowAlpha);
    s_shadowAlpha = ECLAMP(a, 0, kMaxShadowAlpha);
}

void EPs2Shader::SelectTextureTransform(EPs2RC* pRC, int pass, int hardwarePass)
{
    if (m_sd.rp[pass].textureGen != E_TEXGEN_UV0_TRANSFORMED && m_sd.rp[pass].textureGen != E_TEXGEN_UV1_TRANSFORMED &&
        m_sd.rp[pass].textureGen != E_TEXGEN_POSITION)
    {
        return;
    }

    EMat4 transform;
    if (m_sd.rp[pass].passFlags & E_PASS_SCROLL)
    {
        transform.Translate(m_pUpdate->vScrollPos[pass].x, m_pUpdate->vScrollPos[pass].y, 0.0f);
    }
    else
    {
        transform.Id();
    }

    if (m_sd.rp[pass].textureGen == E_TEXGEN_POSITION)
    {
        if (m_sd.rp[pass].projection == 0)
        {
            transform.PreTranslate(m_sd.rp[pass].vUVOffset[0], m_sd.rp[pass].vUVOffset[1], 0.0f);
            transform.PreScale(m_sd.rp[pass].vUVScale[0], m_sd.rp[pass].vUVScale[1], 1.0f);
        }
        else
        {
            transform[0][0] = kProjectionScale;
            transform[1][0] = kProjectionScale;
            transform[1][1] = 0.0f;
            transform[2][1] = 1.0f;
            transform.PreTranslate(m_sd.rp[pass].vUVOffset[0], m_sd.rp[pass].vUVOffset[0], m_sd.rp[pass].vUVOffset[1]);
            transform.PreScale(m_sd.rp[pass].vUVScale[0], m_sd.rp[pass].vUVScale[0], m_sd.rp[pass].vUVScale[1]);
        }
    }
    else
    {
        transform.PreTranslate(m_sd.rp[pass].vUVOffset[0], m_sd.rp[pass].vUVOffset[1], 0.0f);
        transform.PreScale(m_sd.rp[pass].vUVScale[0], m_sd.rp[pass].vUVScale[1], 1.0f);
    }

    transform[2][2] = 0.0f;
    transform[3][2] = 1.0f;
    transform[3][3] = 0.0f;

    ETCTransformSource source;
    switch (m_sd.rp[pass].textureGen)
    {
        case E_TEXGEN_UV0_TRANSFORMED:
            source = E_TCSRC_TC0;
            break;
        case E_TEXGEN_UV1_TRANSFORMED:
            source = E_TCSRC_TC1;
            break;
        default:
            source = E_TCSRC_POSITION;
            break;
    }

    pRC->TextureMatrix(&transform, source, false, false, hardwarePass);
}

void EPs2Shader::SetTexture(ETexture* pTexture, int pass)
{
    if (m_sd.rp[pass].pTexture != pTexture)
    {
        m_sd.rp[pass].pTexture = pTexture;
        Create(m_sd);
    }
}

void EPs2Shader::SetAlphaTestThreshold(float threshold, int pass)
{
    m_sd.rp[pass].alphaTestThreshold = threshold;
    if (m_sd.rp[pass].passFlags & E_PASS_ALPHATEST)
    {
        int reference = GetAlphaReference(m_sd.rp[pass].alphaTestThreshold);
        m_passes[pass].alphaTest = AlphaTestAtLeast(reference);
    }
}

void EPs2Shader::UpdateMaterialCoefficients() { ComputeMaterialCoefficients(); }
