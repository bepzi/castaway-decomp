#include "common/engine/ngc/e_ngcrc.h"
#include "common/engine/ngc/e_ngcshader.h"
#include "common/engine/graphics/e_shader.h"

ENgcShader::ENgcShader() {}

ENgcShader::~ENgcShader() {}

void ENgcShader::SetShadowAlpha(float alpha)
{
    int a = 127.0f * alpha;
    _ngcRenderer.m_shadowAlpha = a < 0 ? 0 : (a > 0x7f ? 0x7f : a);
}

void ENgcShader::Select(ERC* prc, unsigned int overrideColor)
{
    if (this != m_gLastShaderSet)
    {
        m_gLastShaderSet = this;
        for (int i = 0; i < m_sd.nRenderPasses; i++)
        {
            prc->Texture(GetTexture(i), i);
        }
        ((ENgcRC*)prc)->Shader(this, overrideColor);
    }
}

void ENgcShader::SelectForShadowMask(ERC* prc)
{
    prc->Texture(NULL, 0);
    ((ENgcRC*)prc)->Shader(this, 0);
}

bool ENgcShader::Create(EShaderDef& sd)
{
    if (!EShader::Create(sd))
    {
        return false;
    }
    m_sd.geometryModes &=
        ~(E_GEOMETRY_SECONDPASS | E_GEOMETRY_UNKNOWN6 | E_GEOMETRY_TEXTUREMATRIX0 | E_GEOMETRY_TEXTUREMATRIX1);
    return true;
}

void ENgcShader::ChangeMaterial(EMaterial& mat) { EShader::ChangeMaterial(mat); }
