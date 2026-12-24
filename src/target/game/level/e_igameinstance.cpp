#include "target/game/level/e_igameinstance.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/core/e_typeinfo.h"

E_IMPLEMENT_TYPE(EIGameInstance, 0);

E_IMPLEMENT_TYPE_STREAMING(EIGameInstance)

void DigestGeomShaderPtr::UpdateShaderFlags(bool&)
{
    EShader* shader = m_pShader->GetShader();
    m_nShaderFlags = shader->GetShaderDef()->shaderFlags;
    if (shader->IsAlphaShader() && !(m_nShaderFlags & E_SHADER_SORT_UNKNOWN12))
    {
        m_nShaderFlags |= E_SHADER_SORTALPHA;
    }
}

EIGameInstance::EIGameInstance() {}

EIGameInstance::~EIGameInstance() {}
