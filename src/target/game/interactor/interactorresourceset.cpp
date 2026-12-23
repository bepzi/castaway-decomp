#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/core/e_ordertabledata.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/interactor/interactorresourceset.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_textureman.h"

InteractorModule::InteractorResourceSet::InteractorResourceSet() {}

InteractorModule::InteractorResourceSet::~InteractorResourceSet() {}

bool InteractorModule::InteractorResourceSet::AddModel(unsigned int modelId)
{
    eastl::pair<unsigned int, ERModel*>* iter = m_ModelResourceMap.find(modelId);
    if (iter != m_ModelResourceMap.end())
    {
        return false;
    }

    ERModel* pModel = (ERModel*)_modelman.AddRefAsync(modelId);
    m_ModelLoadRequestSet.push_back(modelId);
    if (pModel == NULL)
    {
        return false;
    }

    eastl::pair<eastl::pair<unsigned int, ERModel*>*, bool> insertResult;
    insertResult = m_ModelResourceMap.insert(eastl::make_pair(modelId, pModel));
    return insertResult.second;
}

bool InteractorModule::InteractorResourceSet::RemoveModel(unsigned int modelId)
{
    unsigned int* iter = eastl::find(m_ModelLoadRequestSet.begin(), m_ModelLoadRequestSet.end(), modelId);
    if (iter == m_ModelLoadRequestSet.end())
    {
        return false;
    }

    _modelman.DelRefAsync(modelId, EResourceManager::ENABLE_CACHING);
    m_ModelResourceMap.erase(modelId);
    m_ModelLoadRequestSet.erase(iter);
    return true;
}

ERModel* InteractorModule::InteractorResourceSet::GetModel(unsigned int modelId)
{
    eastl::pair<unsigned int, ERModel*>* iter = m_ModelResourceMap.find(modelId);
    if (iter == m_ModelResourceMap.end())
    {
        ERModel* pModel = (ERModel*)_modelman.GetRef(modelId);
        if (pModel)
        {
            eastl::pair<eastl::pair<unsigned int, ERModel*>*, bool> insertResult;
            insertResult = m_ModelResourceMap.insert(eastl::make_pair(modelId, pModel));
            return pModel;
        }
        return NULL;
    }

    return iter->second;
}

bool InteractorModule::InteractorResourceSet::AddShader(unsigned int shaderId)
{
    eastl::pair<unsigned int, ERShader*>* iter = m_ShaderResourceMap.find(shaderId);
    if (iter != m_ShaderResourceMap.end())
    {
        return false;
    }

    ERShader* pShader = (ERShader*)_shaderman.AddRefAsync(shaderId);
    m_ShaderLoadRequestSet.push_back(shaderId);
    if (pShader == NULL)
    {
        return false;
    }

    eastl::pair<eastl::pair<unsigned int, ERShader*>*, bool> insertResult;
    insertResult = m_ShaderResourceMap.insert(eastl::make_pair(shaderId, pShader));
    return insertResult.second;
}

bool InteractorModule::InteractorResourceSet::RemoveShader(unsigned int shaderId)
{
    unsigned int* iter = eastl::find(m_ShaderLoadRequestSet.begin(), m_ShaderLoadRequestSet.end(), shaderId);
    if (iter == m_ShaderLoadRequestSet.end())
    {
        return false;
    }

    _shaderman.DelRefAsync(shaderId, EResourceManager::ENABLE_CACHING);
    m_ShaderResourceMap.erase(shaderId);
    m_ShaderLoadRequestSet.erase(iter);
    return true;
}

ERShader* InteractorModule::InteractorResourceSet::GetShader(unsigned int shaderId)
{
    eastl::pair<unsigned int, ERShader*>* iter = m_ShaderResourceMap.find(shaderId);
    if (iter == m_ShaderResourceMap.end())
    {
        ERShader* pShader = (ERShader*)_shaderman.GetRef(shaderId);
        if (pShader)
        {
            eastl::pair<eastl::pair<unsigned int, ERShader*>*, bool> insertResult;
            insertResult = m_ShaderResourceMap.insert(eastl::make_pair(shaderId, pShader));
            return pShader;
        }
        return NULL;
    }

    return iter->second;
}

bool InteractorModule::InteractorResourceSet::AddTexture(unsigned int textureId)
{
    eastl::pair<unsigned int, ERTexture*>* iter = m_TextureResourceMap.find(textureId);
    if (iter != m_TextureResourceMap.end())
    {
        return false;
    }

    ERTexture* pTexture = (ERTexture*)_textureman.AddRefAsync(textureId);
    m_TextureLoadRequestSet.push_back(textureId);
    if (pTexture == NULL)
    {
        return false;
    }

    eastl::pair<eastl::pair<unsigned int, ERTexture*>*, bool> insertResult;
    insertResult = m_TextureResourceMap.insert(eastl::make_pair(textureId, pTexture));
    return insertResult.second;
}

bool InteractorModule::InteractorResourceSet::RemoveTexture(unsigned int textureId)
{
    unsigned int* iter = eastl::find(m_TextureLoadRequestSet.begin(), m_TextureLoadRequestSet.end(), textureId);
    if (iter == m_TextureLoadRequestSet.end())
    {
        return false;
    }

    _textureman.DelRefAsync(textureId, EResourceManager::ENABLE_CACHING);
    m_TextureResourceMap.erase(textureId);
    m_TextureLoadRequestSet.erase(iter);
    return true;
}

ERTexture* InteractorModule::InteractorResourceSet::GetTexture(unsigned int textureId)
{
    eastl::pair<unsigned int, ERTexture*>* iter = m_TextureResourceMap.find(textureId);
    if (iter == m_TextureResourceMap.end())
    {
        ERTexture* pTexture = (ERTexture*)_textureman.GetRef(textureId);
        if (pTexture)
        {
            eastl::pair<eastl::pair<unsigned int, ERTexture*>*, bool> insertResult;
            insertResult = m_TextureResourceMap.insert(eastl::make_pair(textureId, pTexture));
            return pTexture;
        }
        return NULL;
    }

    return iter->second;
}

void InteractorModule::InteractorResourceSet::ClearSet()
{
    for (unsigned int* iter = m_ModelLoadRequestSet.begin(); iter != m_ModelLoadRequestSet.end(); iter++)
    {
        _modelman.DelRefAsync(*iter, EResourceManager::ENABLE_CACHING);
    }
    m_ModelResourceMap.clear();
    m_ModelLoadRequestSet.clear();

    for (unsigned int* iter = m_ShaderLoadRequestSet.begin(); iter != m_ShaderLoadRequestSet.end(); iter++)
    {
        _shaderman.DelRefAsync(*iter, EResourceManager::ENABLE_CACHING);
    }
    m_ShaderResourceMap.clear();
    m_ShaderLoadRequestSet.clear();

    for (unsigned int* iter = m_TextureLoadRequestSet.begin(); iter != m_TextureLoadRequestSet.end(); iter++)
    {
        _textureman.DelRefAsync(*iter, EResourceManager::ENABLE_CACHING);
    }
    m_TextureResourceMap.clear();
    m_TextureLoadRequestSet.clear();

    m_DrawOrderTableDataSet.clear();
}

void InteractorModule::InteractorResourceSet::AddOrderTableData(const EOrderTableData& data)
{
    m_DrawOrderTableDataSet.push_back(data);
    m_DrawOrderTableDataSet.back().pNext = NULL;
}

EOrderTableData* InteractorModule::InteractorResourceSet::GetOrderTableData(unsigned int tableId)
{
    if (tableId >= m_DrawOrderTableDataSet.size())
    {
        return NULL;
    }
    return &m_DrawOrderTableDataSet[tableId];
}
