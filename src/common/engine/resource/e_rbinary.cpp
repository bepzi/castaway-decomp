#include "common/engine/resource/e_rbinary.h"
#include "common/base/core/e_debug.h"
#include "common/engine/manager/e_binaryman.h"
#include "common/engine/manager/e_characterman.h"
#include "common/base/core/e_typeinfo.h"

E_IMPLEMENT_TYPE(ERBinary, 0);
E_IMPLEMENT_TYPE_STREAMING(ERBinary)

ERBinary::ERBinary()
{
    m_pData = NULL;
    m_dataSize = 0;
}

ERBinary::~ERBinary() { Deallocate(); }

void ERBinary::Deallocate()
{
    _binaryman.Free(m_pData);
    m_pData = NULL;
    m_dataSize = 0;
}

static const int kBinaryVersion = 6;

void ERBinary::Load(EFile* pFile, unsigned int)
{
    _binaryman.Free(m_pData);
    m_pData = NULL;
    m_dataSize = 0;

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*pFile, 'BINR', kBinaryVersion, kBinaryVersion))
    {
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    m_pData = _binaryman.Alloc(resourceHeader.m_nSize, 8);
    m_dataSize = resourceHeader.m_nSize;
    pFile->Read(m_pData, resourceHeader.m_nSize);
}
