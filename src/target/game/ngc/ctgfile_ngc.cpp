#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/ctgfile.h"

#include <stdio.h>
#include <string.h>
#include "common/base/ngc/e_ngcfilesystem.h"

CTGFileManager CTGFileManager::sTheMgr;

CTGFile::~CTGFile() {}

class CTGFileImpl : private CTGFile
{
public:
    virtual ~CTGFileImpl();
    virtual int Read(void* buf, int n);
    virtual int Write(void*, int);
    virtual bool Seek(int pos);
    virtual int Tell();
    virtual int GetSize();
    virtual bool SetSize(int);
    virtual bool IsWritable();
    virtual bool ReadBytes(unsigned char* buf, int n);
    virtual bool WriteBytes(unsigned char* buf, int n);
    virtual bool ReadByte(unsigned char* b);
    virtual bool WriteByte(unsigned char b);
    virtual bool ReadInteger(int* i);
    virtual bool WriteInteger(int i);
    virtual bool ReadFloat(float* f);
    virtual bool WriteFloat(float f);
    virtual bool ReadString(char* buf, int);
    virtual bool WriteString(const char* buf);
    virtual bool Flush();
    virtual bool FlushCache();
    virtual char* GetName() { return msFilename.c_str(); }
    CTGFileImpl(void*, int, int, bool);
    bool SeekRelative(int offset);

    friend class CTGFileManager;

private:
    StackString<kMaxPathLength> msFilename;
    FILE* m_pFile;
};

CTGFileImpl::CTGFileImpl(void*, int, int, bool) { m_pFile = NULL; }

CTGFileImpl::~CTGFileImpl()
{
    if (m_pFile)
    {
        efclose(m_pFile);
    }
    m_pFile = NULL;
    FlushCache();
}

int CTGFileImpl::GetSize()
{
    int oldPos = eftell(m_pFile);
    efseek(m_pFile, 0, SEEK_END);
    int size = eftell(m_pFile);
    efseek(m_pFile, oldPos, SEEK_SET);
    return size;
}

bool CTGFileImpl::IsWritable() { return false; }

int CTGFileImpl::Read(void* buf, int n)
{
    if (m_pFile)
    {
        return efread(buf, 1, n, m_pFile);
    }
    return 0;
}

int CTGFileImpl::Write(void*, int) { return 0; }

bool CTGFileImpl::Seek(int pos)
{
    efseek(m_pFile, pos, SEEK_SET);
    return true;
}

bool CTGFileImpl::SeekRelative(int offset)
{
    efseek(m_pFile, offset, SEEK_CUR);
    return true;
}

int CTGFileImpl::Tell()
{
    if (m_pFile)
    {
        return eftell(m_pFile);
    }
    return 0;
}

bool CTGFileImpl::SetSize(int) { return false; }

bool CTGFileImpl::Flush() { return false; }

bool CTGFileImpl::FlushCache() { return true; }

bool CTGFileImpl::ReadBytes(unsigned char* buf, int n) { return Read(buf, n) != 0; }

bool CTGFileImpl::WriteBytes(unsigned char* buf, int n)
{
    int bytes = Write(buf, n);
    return bytes == n;
}

bool CTGFileImpl::ReadByte(unsigned char* b) { return ReadBytes(b, 1); }

bool CTGFileImpl::WriteByte(unsigned char b) { return WriteBytes(&b, 1); }

bool CTGFileImpl::ReadInteger(int* i) { return ReadBytes((unsigned char*)i, sizeof(*i)); }

bool CTGFileImpl::WriteInteger(int i) { return WriteBytes((unsigned char*)&i, sizeof(i)); }

bool CTGFileImpl::ReadFloat(float* f) { return ReadBytes((unsigned char*)f, sizeof(*f)); }

bool CTGFileImpl::WriteFloat(float f) { return WriteBytes((unsigned char*)&f, sizeof(f)); }

static const int kLongStringMarker = 255;

bool CTGFileImpl::ReadString(char* buf, int)
{
    unsigned char bytelen;
    int len;
    if (!ReadByte(&bytelen))
    {
        return false;
    }

    if (bytelen == kLongStringMarker)
    {
        ReadInteger(&len);
    }
    else
    {
        len = bytelen;
    }

    // POTENTIAL RETAIL BUG: ignores the buffer size
    if (ReadBytes((unsigned char*)buf, len))
    {
        buf[len] = 0;
        return true;
    }
    return false;
}

bool CTGFileImpl::WriteString(const char* buf)
{
    int len = strlen(buf);
    if (len < kLongStringMarker)
    {
        if (!WriteByte(len))
        {
            return false;
        }
    }
    else
    {
        if (!WriteByte(kLongStringMarker))
        {
            return false;
        }
        if (!WriteInteger(len))
        {
            return false;
        }
    }
    return WriteBytes((unsigned char*)buf, len);
}

CTGFileManager::CTGFileManager() {}

CTGFileManager::~CTGFileManager() {}

CTGFile* CTGFileManager::OpenFile(const char* name, bool bWritable)
{
    StackString<kMaxPathLength> sName(name);
    FILE* pFile = efopen(name, bWritable ? "r+b" : "rb");
    if (pFile)
    {
        CTGFileImpl* f = new CTGFileImpl(NULL, 0, 0, false);
        f->m_pFile = pFile;
        f->msFilename = sName;
        return (CTGFile*)f;
    }
    return NULL;
}

void CTGFileManager::ReleaseFile(CTGFile* f) { delete f; }

bool CTGFileManager::CreateFile(const char*) { return true; }

bool CTGFileManager::DeleteFile(const char*) { return true; }

bool CTGFileManager::FileExists(const char* name)
{
    FILE* pFile = efopen(name, "rb");
    if (pFile)
    {
        efclose(pFile);
    }
    return pFile != NULL;
}

int CTGFileManager::GetFileSize(const char* name)
{
    int size = 0;
    FILE* pFile = efopen(name, "rb");
    if (pFile)
    {
        efseek(pFile, 0, SEEK_END);
        size = eftell(pFile);
        efclose(pFile);
    }
    return size;
}
