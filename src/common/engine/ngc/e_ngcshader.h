#ifndef COMMON_ENGINE_NGC_E_NGCSHADER_H
#define COMMON_ENGINE_NGC_E_NGCSHADER_H

#include "common/engine/graphics/e_shader.h"

struct EMaterial;
class ERC;
struct EShaderDef;

class ENgcShader : public EShader
{
public:
    virtual ~ENgcShader();
    virtual void Select(ERC* prc, unsigned int overrideColor);
    virtual void SelectForShadowMask(ERC* prc);
    virtual bool Create(EShaderDef& sd);
    virtual void ChangeMaterial(EMaterial& mat);
    ENgcShader();
    static void SetShadowAlpha(float alpha);
};

#endif
