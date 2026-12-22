#include "common/base/core/e_file.h"
#include "common/base/ngc/e_ngcfilesystem.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include "common/base/e_standard_trace.h"

class EWiicorderFile : public EFile
{
public:
    virtual ~EWiicorderFile();
    virtual void Destroy();
    virtual size_t Read(void*, size_t);
    virtual size_t Write(const void* pData, size_t nSize);
    virtual size_t Seek(int, EFile::SeekType);
    virtual size_t Tell() const;
    virtual bool Flush();
    virtual EFile::ErrorCode GetLastError() const;
    virtual void* GetSystemHandle() const;
    static EFile* Creator(EFile* pFile,
                          const char* fileName,
                          const char* mode,
                          EFile::DeviceType,
                          EFile::AccessMode,
                          unsigned int);
    EWiicorderFile();

protected:
    int m_channel;

    static int m_channelCounter;
};

int EWiicorderFile::m_channelCounter = 1;

EWiicorderFile::~EWiicorderFile() {}

EWiicorderFile::EWiicorderFile()
{
    static bool firstFile = true;
    if (firstFile)
    {
        EORDbgTrace("<~{all|closeall}~{}~>\n");
        firstFile = false;
    }
}

EFile* EWiicorderFile::Creator(EFile* pFile,
                               const char* fileName,
                               const char* mode,
                               EFile::DeviceType,
                               EFile::AccessMode,
                               unsigned int)
{
    char OpenCommand[512];
    if (strcmp(mode, "r") == 0)
    {
        return NULL;
    }

    EWiicorderFile* wiiFile = new EWiicorderFile;
    pFile = wiiFile;
    wiiFile->m_channel = m_channelCounter++;

    const char* localPath = "";
    if (fileName[0] != '/' && fileName[0] != '\\' && fileName[1] != ':')
    {
        localPath = "R:/output/disks/wii/";
    }

    Sprintf(OpenCommand, "<~{%d|open|%s%s}~{}~>\n", ((EWiicorderFile*)pFile)->m_channel, localPath, fileName);
    EORDbgTrace("\n");
    EORDbgTrace(OpenCommand);
    return pFile;
}

void EWiicorderFile::Destroy() { delete this; }

static const int kMaxLineLength = 1000;

size_t EWiicorderFile::Write(const void* pData, size_t nSize)
{
    size_t sizeleft = nSize;
    char* pStringleft = (char*)pData;
    char WriteCommand[1024];

    while (sizeleft != 0)
    {
        int len;
        char* pNewline = strchr(pStringleft, '\n');
        if (pNewline)
        {
            len = pNewline + 1 - pStringleft;
        }
        else
        {
            len = strlen(pStringleft);
        }

        if (len > kMaxLineLength)
        {
            Sprintf(WriteCommand,
                    "Single line output to a Wiicorder file is longer than the %d buffer. It is %d in length. Breaking "
                    "the line.",
                    kMaxLineLength, len);
            EORDbgTrace(WriteCommand);
            len = kMaxLineLength;
        }

        Sprintf(WriteCommand, "<~{%d}~{", m_channel);
        strncat(WriteCommand, pStringleft, len);
        strcat(WriteCommand, "}~>\n");
        EORDbgTrace(WriteCommand);

        pStringleft += len;
        // POTENTIAL RETAIL BUG: sizeleft can wrap
        sizeleft -= len;
    }

    return nSize;
}

size_t EWiicorderFile::Read(void*, size_t)
{
    EORDbgTrace("Attempting to read from a WiicorderFile.  This is not possible");
    return 0;
}

size_t EWiicorderFile::Seek(int, EFile::SeekType)
{
    EORDbgTrace("Attempting to seek within a WiicorderFile.  This is not possible");
    return 0;
}

size_t EWiicorderFile::Tell() const
{
    EORDbgTrace("Attempting to tell the position within a WiicorderFile.  This is not possible");
    return 0;
}

bool EWiicorderFile::Flush() { return true; }

EFile::ErrorCode EWiicorderFile::GetLastError() const { return EFile::ER_NONE; }

void* EWiicorderFile::GetSystemHandle() const { return NULL; }
