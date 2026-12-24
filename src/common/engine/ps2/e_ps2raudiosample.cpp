#include "common/engine/ps2/e_ps2raudiosample.h"
#include "common/engine/ps2/e_ps2audiosampleman.h"
#include "common/engine/ps2/ps2discfileman.h"
#include "common/base/core/e_file.h"
#include "common/base/ps2/e_ps2sleep.h"

static const int kReadRetryDelay = 10;

void* EPs2VagHeader::operator new(size_t size)
{ return _pAudiosampleman->Alloc((size + kAlignment - 1) & ~(kAlignment - 1), kAlignment); }

ERSampledata::ERSampledata() { m_pHeader = NULL; }

ERSampledata::~ERSampledata()
{
    _ps2AudioSampleMan.FreeSampleMemory(this);
    m_pHeader->m_spuAddress = 0;
    _pAudiosampleman->Free(m_pHeader);
    m_pHeader = NULL;
}

void ERSampledata::SetNoSample(const char* pszReason)
{ SetDefaultHeader(pszReason, EPs2AudioSampleManager::kNoSampleAddress); }

bool ERSampledata::Load(EFile* pFile, int offset)
{
    m_pHeader = new EPs2VagHeader;

    bool bOk = ReadHeader(m_pHeader, pFile, true, offset);
    if (!bOk)
    {
        bOk = ReadHeader(m_pHeader, pFile, false, -1);
    }

    return bOk;
}

bool ERSampledata::ReadHeader(EPs2VagHeader* pHeader, EFile* pFile, bool bAtEnd, int offset)
{
    EPs2DiscReadRequest request;
    ESleep sleep;
    bool bOk = true;

    int oldPos = pFile->Tell();
    bool bSought = false;

    if (offset != -1)
    {
        pFile->Seek(offset, EFile::ST_CURRENT);
        bSought = true;
    }
    else if (bAtEnd)
    {
        pFile->Seek(-(int)sizeof(EPs2VagHeader), EFile::ST_END);
        bSought = true;
    }

    request.m_structSize = sizeof(request);
    request.m_fields = EPs2DiscFileInfo::kFieldMode | EPs2DiscFileInfo::kFieldOffset;
    request.m_mode = EPs2DiscFileInfo::kModeDirect;
    request.m_offset = pFile->Tell();
    request.m_flags = 0;
    request.m_handle = (unsigned int)pFile->GetSystemHandle();
    request.m_size = sizeof(EPs2VagHeader);
    request.m_pBuffer = (char*)pHeader;

    int bytesRead = 0;
    do
    {
        int result = _discFileMan.Read(request);
        if (result > 0)
        {
            bytesRead += result;
            request.m_pBuffer += result;
            request.m_offset += result;
            request.m_size -= result;
        }
        else if (result < 0)
        {
            sleep.Sleep(kReadRetryDelay);
        }
        else
        {
            bOk = false;
            break;
        }
    } while (bytesRead < (int)sizeof(EPs2VagHeader));

    pFile->Seek(bytesRead, EFile::ST_CURRENT);
    if (bSought)
    {
        pFile->Seek(oldPos, EFile::ST_SET);
    }

    if (bOk && pHeader->m_magic != *(const unsigned int*)"VAGp")
    {
        return false;
    }

    pHeader->m_looping = false;
    return bOk;
}

bool ERSampledata::Reload(EFile* pFile, int offset)
{
    bool bOk = ReadHeader(m_pHeader, pFile, true, offset);
    if (!bOk)
    {
        SetNoSample("Failed Load");
    }
    return bOk;
}
