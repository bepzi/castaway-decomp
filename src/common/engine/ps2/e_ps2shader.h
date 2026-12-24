#ifndef COMMON_ENGINE_PS2_E_PS2SHADER_H
#define COMMON_ENGINE_PS2_E_PS2SHADER_H

#include "common/base/core/e_array.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/manager/e_shaderman.h"

class EPs2RC;

static const float kMaterialScale = 128.0f;

struct EPs2ShaderPass
{
    unsigned char blend;
    unsigned short alphaTest;
    unsigned char depthTest;
    unsigned char textureFunction;
    unsigned char texCoordSource;
    unsigned char depthWriteDisabled;
};

class EPs2Shader : public EShader
{
public:
    void* operator new(size_t size) { return _shaderman.Alloc(size, 16); }
    void operator delete(void* p) { _shaderman.Free(p); }
    EPs2Shader();
    virtual ~EPs2Shader();
    virtual void Select(ERC*, unsigned int);
    virtual void SelectForShadowMask(ERC* prc);
    virtual bool Create(EShaderDef& sd);
    virtual void SetTexture(ETexture* pTexture, int pass);
    virtual void SetAlphaTestThreshold(float threshold, int pass);
    virtual void UpdateMaterialCoefficients();
    static void InitClass();
    static void SetShadowAlpha(float alpha);
    static void SetExtraGeometryModes(unsigned short modes) { m_extraGeometryModes = modes; }
    static void SetupShadowPass(ERC* prc);
    void SelectPasses(EPs2RC* pRC, int nPasses, int pass0, int hardwarePass0, int pass1, int hardwarePass1);

    static unsigned short m_extraGeometryModes;

protected:
    void UnknownCreate();
    void SelectAllPasses(EPs2RC* pRC);
    void SelectPass(EPs2RC* pRC, int pass, int hardwarePass);
    void SelectTextureTransform(EPs2RC* pRC, int pass, int hardwarePass);

    void EnableEnvironmentMap(int pass, unsigned short textureMatrixModes, ETextureGen textureGen)
    {
        ETCTransformSource source = E_TCSRC_REFLECT;
        if (textureGen == E_TEXGEN_NORMAL)
        {
            source = E_TCSRC_NORMAL;
        }

        m_geometryModes |= textureMatrixModes;
        m_passes[pass].texCoordSource = source;
    }

    void ComputeMaterialCoefficients()
    {
        if (m_geometryModes & E_GEOMETRY_LIGHTING)
        {
            m_vAmbientCoefficients[0] = m_sd.mat.vAmbientColor[0] * kMaterialScale;
            m_vAmbientCoefficients[1] = m_sd.mat.vAmbientColor[1] * kMaterialScale;
            m_vAmbientCoefficients[2] = m_sd.mat.vAmbientColor[2] * kMaterialScale;
            m_vDiffuseCoefficients[0] = m_sd.mat.vDiffuseColor[0] * kMaterialScale;
            m_vDiffuseCoefficients[1] = m_sd.mat.vDiffuseColor[1] * kMaterialScale;
            m_vDiffuseCoefficients[2] = m_sd.mat.vDiffuseColor[2] * kMaterialScale;
        }
    }

    static unsigned char s_shadowAlpha;

    unsigned short m_geometryModes;
    unsigned short m_shadowAlphaTest;
    EVec3 m_vAmbientCoefficients;
    EVec3 m_vDiffuseCoefficients;
    TArray<EPs2ShaderPass, TArrayDefaultAllocator> m_passes;
};

#endif
