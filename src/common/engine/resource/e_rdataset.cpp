#include "common/engine/resource/e_resloader.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/hddthread.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_file.h"
#include "common/engine/manager/e_datasetman.h"

E_IMPLEMENT_TYPE(ERDataset, 0);

ERDataset::ERDataset() {}

#pragma auto_inline off
ERDataset::~ERDataset() { Deallocate(); }
#pragma auto_inline reset

void ERDataset::Deallocate()
{
    DelRefSubResources();
    eastl::vector<ResourceInfo, eastl::allocator> temp;
    temp.swap(m_resourceList);
}

void ERDataset::AddRefSubResources()
{
    for (unsigned int i = 0; i < m_resourceList.size(); i++)
    {
        if (!m_resourceList[i].m_resource && m_resourceList[i].m_manager && m_resourceList[i].m_id)
        {
            m_resourceList[i].m_resource = m_resourceList[i].m_manager->AddRef(m_resourceList[i].m_id, NULL, 0);
        }
    }
}

void ERDataset::DelRefSubResources()
{
    for (unsigned int i = 0; i < m_resourceList.size(); i++)
    {
        if (m_resourceList[i].m_resource)
        {
            if (m_resourceList[i].m_manager &&
                m_resourceList[i].m_manager->m_nManagerType != EResourceManager::kManagerTypeFlashes &&
                m_resourceList[i].m_manager->m_nManagerType != EResourceManager::kManagerTypeModels)
            {
                m_resourceList[i].m_manager->DelRef(m_resourceList[i].m_id, EResourceManager::ENABLE_CACHING);
            }
            else
            {
                m_resourceList[i].m_resource->DelRef();
            }
            m_resourceList[i].m_resource = NULL;
        }
    }
}

bool ERDataset::TryIncrementSubResources()
{
    for (unsigned int i = 0; i < m_resourceList.size(); i++)
    {
        if (!m_resourceList[i].m_resource && m_resourceList[i].m_manager && m_resourceList[i].m_id)
        {
            if (!m_resourceList[i].m_manager->TryIncrementResource(m_resourceList[i].m_id,
                                                                   &m_resourceList[i].m_resource))
            {
                DelRefSubResources();
                return false;
            }
        }
    }
    return true;
}

void ERDataset::Load(EFile* pFile,
                     unsigned int uLength,
                     bool (*pFilterCheckCB)(unsigned int, unsigned int, void*, int),
                     void* pFilterUserData,
                     int meta)
{
    unsigned int uStartOffs = pFile->Tell();
    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*pFile, 'DTST', 10, 10))
    {
        return;
    }
    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    _datasetman.SetLoadProgress(0.0f);
    Deallocate();
    char buf[64];
    pFile->Read(buf, sizeof(buf));
    int nResources;
    pFile->Read(&nResources, sizeof(nResources));
    m_resourceList.reserve(nResources);
    for (int i = 0; i < nResources; i++)
    {
        char szTypeName[32];
        if (pFile->Read(szTypeName, sizeof(szTypeName)) != 0x20 || !szTypeName[0])
        {
            break;
        }
        EResourceManager* pManager = _pResLoader->FindResourceManager(szTypeName);
        if (!pManager)
        {
            unsigned int id;
            unsigned int size;
            unsigned int alignOffset;
            pFile->Read(&id, sizeof(id));
            pFile->Read(&size, sizeof(size));
            pFile->Read(&alignOffset, sizeof(alignOffset));
            if (alignOffset)
            {
                pFile->Seek(alignOffset, EFile::ST_CURRENT);
            }
            pFile->Seek(size, EFile::ST_CURRENT);
        }
        else
        {
            int iFileOffsDiff = pFile->Tell() - uStartOffs;
            _datasetman.SetLoadProgress(iFileOffsDiff / (float)uLength);
            unsigned int id;
            unsigned int size;
            unsigned int alignOffset;
            pFile->Read(&id, sizeof(id));
            pFile->Read(&size, sizeof(size));
            pFile->Read(&alignOffset, sizeof(alignOffset));
            if (alignOffset)
            {
                pFile->Seek(alignOffset, EFile::ST_CURRENT);
            }
            if (pFilterCheckCB && !pFilterCheckCB(GetResId(), id, pFilterUserData, meta))
            {
                pFile->Seek(size, EFile::ST_CURRENT);
            }
            else
            {
                EResource* pResource = pManager->AddRef(id, pFile, size);
                if (pResource)
                {
                    ResourceInfo resInfo;
                    resInfo.m_id = id;
                    resInfo.m_manager = pManager;
                    resInfo.m_resource = pResource;
                    m_resourceList.push_back(resInfo);
                }
            }
        }
    }
    _datasetman.SetLoadProgress(-1.0f);
}
