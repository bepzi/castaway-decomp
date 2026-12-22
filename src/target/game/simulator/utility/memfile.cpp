#include "target/game/simulator/utility/memfile.h"
#include "target/game/simulator/utility/ctgfile.h"
#include "target/game/simulator/core/resfile.h"

static const int kBufferGranularity = 4 * 1024;

int MemFile::WriteBlock(const void* src_buffer, int* blockSize)
{
    int result = 0;
    if (!ValidFile())
    {
        result = kResErrNotOpen;
    }
    else if (!fWritable)
    {
        result = kResErrNotWritable;
    }
    else
    {
        unsigned int newFilePos = fFilePos + *blockSize;
        if (newFilePos > fBufferSize)
        {
            newFilePos = (newFilePos + kBufferGranularity) & ~(kBufferGranularity - 1);
            void* newBuffer = MainHeap()->MallocAlignedWrapper(newFilePos, kBufferAlign, 0, 0);
            if (newBuffer == NULL)
            {
                // POTENTIAL RETAIL BUG: newFilePos is rounded up
                *blockSize += fBufferSize - newFilePos;
                if (*blockSize < 0)
                    *blockSize = 0;
                result = kResErrBufferFull;
            }
            else
            {
                if (fBuffer)
                {
                    memcpy(newBuffer, fBuffer, fBufferSize);
                    MainHeap()->Free(fBuffer);
                }
                fBuffer = (unsigned char*)newBuffer;
                fBufferSize = newFilePos;
            }
        }

        memcpy(fBuffer + fFilePos, src_buffer, *blockSize);
        fFilePos += *blockSize;
        if (*blockSize != 0)
        {
            newFilePos = fFilePos;
            if (fEndOfFile > newFilePos)
                newFilePos = fEndOfFile;
            fEndOfFile = newFilePos;
            fDirty = true;
        }
    }
    return result;
}

int MemFile::GetFileSize(int* filesize)
{
    if (!ValidFile())
        return kResErrNotOpen;
    *filesize = fEndOfFile;
    return 0;
}

int MemFile::SetFileSize(int filesize)
{
    int result = 0;
    if (!ValidFile())
        result = kResErrNotOpen;
    else if (!fWritable)
        result = kResErrNotWritable;
    else if (filesize < 0)
        result = kResErrFailed;
    else
    {
        fFilePos = filesize;
        fEndOfFile = filesize;
    }
    return result;
}

int MemFile::Create(const StringBuffer& name)
{
    if (ValidFile())
        return kResErrAlreadyOpen;
    if (GetCTGFileManager()->FileExists(name.c_str()))
        return kResErrFileExists;
    return GetCTGFileManager()->CreateFile(name.c_str()) ? 0 : kResErrCreateFailed;
}

int MemFile::Delete(const StringBuffer& name)
{
    if (ValidFile())
        return kResErrAlreadyOpen;
    if (!GetCTGFileManager()->FileExists(name.c_str()))
        return kResErrFileNotFound;
    return GetCTGFileManager()->DeleteFile(name.c_str()) ? 0 : kResErrDeleteFailed;
}

MemFile::MemFile()
{
    fDirty = false;
    fWritable = false;
    fBuffer = NULL;
    fEndOfFile = 0;
    fFilePos = 0;
    fBufferSize = 0;
}

MemFile::~MemFile()
{
    if (fBuffer)
    {
        Close();
    }
}

int MemFile::Open(const StringBuffer& name)
{
    if (ValidFile())
        return kResErrAlreadyOpen;

    CTGFile* file = GetCTGFileManager()->OpenFile(name.c_str(), false);
    fWritable = true;
    fDirty = false;
    if (file == NULL)
        return kResErrFailed;

    fFilename = name;
    fFilePos = 0;
    fEndOfFile = file->GetSize();
    fBufferSize = (fEndOfFile + kBufferGranularity) & ~(kBufferGranularity - 1);
    fBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(fBufferSize, kBufferAlign, 0, 0);
    if (fBuffer == NULL)
    {
        GetCTGFileManager()->ReleaseFile(file);
        return kResErrFailed;
    }

    file->Read(fBuffer, fEndOfFile);
    GetCTGFileManager()->ReleaseFile(file);
    return 0;
}

int MemFile::Close()
{
    ValidFile();
    int result = 0;
    if (fBuffer)
    {
        if (fWritable && fDirty)
            Flush();
        MainHeap()->Free(fBuffer);
        fBuffer = NULL;
    }
    else
    {
        result = kResErrNotOpen;
    }
    return result;
}

int MemFile::ReadBlock(void* dest_buffer, int* blockSize)
{
    int result = 0;
    if (!ValidFile())
        return kResErrNotOpen;

    int maxBytes = fEndOfFile - fFilePos;
    if (maxBytes < 0)
    {
        result = kResErrEndOfFile;
        *blockSize = 0;
    }
    else
    {
        if (*blockSize > maxBytes)
        {
            *blockSize = maxBytes;
            result = kResErrEndOfFile;
        }
        memcpy(dest_buffer, fBuffer + fFilePos, *blockSize);
        fFilePos += *blockSize;
    }
    return result;
}

int MemFile::SetPos(int fromStart)
{
    if (!ValidFile())
        return kResErrNotOpen;
    if (fromStart < 0)
        return kResErrFailed;
    fFilePos = fromStart;
    return 0;
}

bool MemFile::ValidFile() { return fBuffer != NULL; }

int MemFile::Flush()
{
    if (!ValidFile())
        return kResErrNotOpen;

    if (fWritable && fDirty)
    {
        CTGFile* file = GetCTGFileManager()->OpenFile(fFilename.c_str(), true);
        if (file == NULL && GetCTGFileManager()->CreateFile(fFilename.c_str()))
        {
            file = GetCTGFileManager()->OpenFile(fFilename.c_str(), true);
        }

        if (file)
        {
            file->WriteBytes(fBuffer, fEndOfFile);
            file->SetSize(fEndOfFile);
            GetCTGFileManager()->ReleaseFile(file);
            fDirty = false;
        }
    }
    return 0;
}

int MemFile::GetFileName(StringBuffer& name)
{
    if (!ValidFile())
        return kResErrNotOpen;
    name.erase();
    name.append(fFilename, -1);
    return 0;
}

void MemFile::SetFileName(const StringBuffer& name)
{
    fFilename.erase();
    fFilename.append(name, -1);
}
