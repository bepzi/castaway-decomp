#include "common/engine/resource/hddthread.h"

static const unsigned int kCopyBlockSize = 64 * 1024;
static const unsigned int kCopyBufferAlignment = 64;

static unsigned int s_largestArc = 0;
static bool s_paused = false;

unsigned int GetFileSize(const char* path, EFile::DeviceType device)
{
    EFile* pFile;
    if (!_eorFileSys.Create(pFile, path, "rb", device, EFile::AM_UNSPECIFIED, 0))
    {
        return 0;
    }

    unsigned int size = pFile->GetLength();
    _eorFileSys.Destroy(pFile);
    return size;
}

void ResetLargestArc() { s_largestArc = 0; }

unsigned int UpdateLargestArc(unsigned int size)
{
    if (size > s_largestArc)
    {
        s_largestArc = size;
    }
    return s_largestArc;
}

ArcFileInfo::ArcFileInfo() : m_name(NULL), m_manager(NULL), m_sourceLen(0), m_copyStart(0), m_upToDate(false) {}

bool ArcFileInfo::IsCurrent()
{
    if (m_manager && m_name)
    {
        return m_upToDate;
    }
    return false;
}

bool ArcFileInfo::IsNamed(const char* name)
{
    if (!name || !m_name)
    {
        return false;
    }
    return stricmp(m_name, name) == 0;
}

HDDThread::HDDThread()
{
    m_doDelete = false;
    m_doCopy = true;
    m_doFormat = false;
    m_doTest = false;
    memset(m_readSpeed, 0, sizeof(m_readSpeed));
    memset(m_writeSpeed, 0, sizeof(m_writeSpeed));
    memset(m_sceReadSpeed, 0, sizeof(m_sceReadSpeed));
    memset(m_sceWriteSpeed, 0, sizeof(m_sceWriteSpeed));
}

HDDThread g_hddThread;

unsigned int HDDThread::GetSizeToCopy()
{
    unsigned int size = 0;
    for (int i = 0; i < kMaxArcFiles; i++)
    {
        if (!m_arcInfo[i].m_upToDate)
        {
            size += m_arcInfo[i].m_sourceLen;
        }
    }
    return size;
}

void HDDThread::InvalidateArc(const char* name)
{
    int i = FindArc(name);
    if (i >= 0)
    {
        m_arcInfo[i].m_upToDate = false;
    }
}

void HDDThread::StopCopy() { m_doCopy = false; }

bool HDDThread::CopyArc(int i)
{
    ArcFileInfo& arc = m_arcInfo[i];
    EFile* pSource = NULL;
    EFile* pCopy = NULL;
    void* pBuffer = MainHeap()->MallocAlignedWrapper(kCopyBlockSize, kCopyBufferAlignment, 0, 0);

    arc.m_upToDate = false;
    if (_eorFileSys.Create(pSource, arc.m_name, "rb", EFile::DT_DVD, EFile::AM_SEQUENTIAL_SCAN, 0) &&
        _eorFileSys.Create(pCopy, arc.m_name, "wb", EFile::DT_HD0, EFile::AM_SEQUENTIAL_SCAN, 0))
    {
        unsigned int copied = 0;
        while (copied < arc.m_sourceLen && m_doCopy)
        {
            unsigned int size = pSource->Read(pBuffer, kCopyBlockSize);
            if (size == 0 || pCopy->Write(pBuffer, size) != size)
            {
                break;
            }
            copied += size;
        }
        arc.m_upToDate = copied == arc.m_sourceLen;
    }

    _eorFileSys.Destroy(pSource);
    _eorFileSys.Destroy(pCopy);
    MainHeap()->Free(pBuffer);
    return arc.m_upToDate;
}

bool HDDThread::LoadArcSizes(const char* path)
{
    EFile* pFile = NULL;
    if (!_eorFileSys.Create(pFile, path, "r", EFile::DT_HD0, EFile::AM_UNSPECIFIED, 0))
    {
        return false;
    }

    for (int i = 0; i < kMaxArcFiles; i++)
    {
        unsigned int size = 0;
        pFile->Read(&size, sizeof(size));
        m_arcInfo[i].m_upToDate = size == m_arcInfo[i].m_sourceLen;
    }
    _eorFileSys.Destroy(pFile);
    return true;
}

bool HDDThread::SaveArcSizes(const char* path)
{
    EFile* pFile = NULL;
    if (!_eorFileSys.Create(pFile, path, "w", EFile::DT_HD0, EFile::AM_UNSPECIFIED, 0))
    {
        return false;
    }

    for (int i = 0; i < kMaxArcFiles; i++)
    {
        unsigned int size = m_arcInfo[i].IsCurrent() ? m_arcInfo[i].m_sourceLen : 0;
        pFile->Write(&size, sizeof(size));
    }
    _eorFileSys.Destroy(pFile);
    return true;
}

void HDDThread::Main() {}

int HDDThread::FindArc(const char* name)
{
    for (int i = 0; i < kMaxArcFiles; i++)
    {
        if (m_arcInfo[i].IsNamed(name))
        {
            return i;
        }
    }
    return -1;
}

bool HDDThread::ArcIsCurrent(const char* name) { return ArcIsCurrent(FindArc(name)); }

bool HDDThread::ArcIsCurrent(int i)
{
    if (i >= 0 && i < kMaxArcFiles)
    {
        return m_arcInfo[i].IsCurrent();
    }
    return false;
}

unsigned int HDDThread::GetArcSourceLen(int i)
{
    if (i >= 0 && i < kMaxArcFiles)
    {
        return m_arcInfo[i].m_sourceLen;
    }
    return 0;
}

unsigned int HDDThread::GetArcCopyStart(int i)
{
    if (i >= 0 && i < kMaxArcFiles)
    {
        return m_arcInfo[i].m_copyStart;
    }
    return 0;
}

#if defined(EA_PLATFORM_PS2)
static const int kPriorityHigh = 96;
static const int kPriorityLow = 98;
#elif defined(EA_PLATFORM_REVOLUTION)
static const int kPriorityHigh = 23;
static const int kPriorityLow = 25;
#else
static const int kPriorityHigh = 2;
static const int kPriorityLow = 4;
#endif

void HDDThread::SetPriorityHigh()
{
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized())
    {
        SetPriority(kPriorityHigh);
    }
}

void HDDThread::SetPriorityLow()
{
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized())
    {
        SetPriority(kPriorityLow);
    }
}

void HDDThread::Pause() { s_paused = true; }

void HDDThread::Resume() { s_paused = false; }
