#include "target/game/simulator/utility/memfile.h"
#include "target/game/simulator/utility/ctgfile.h"

int MemFile::WriteBlock(const void* src_buffer, int* blockSize)
{
    int result = 0;
    if (!ValidFile())
    {
        result = -0x31;
    }
    else if (!fWritable)
    {
        result = -0x2d;
    }
    else
    {
        unsigned int newFilePos = fFilePos + *blockSize;
        if (newFilePos > fBufferSize)
        {
            newFilePos = (newFilePos + 0x1000) & ~0xFFF;
            void* newBuffer = MainHeap()->MallocAlignedWrapper(newFilePos, 0x40, 0, 0);
            if (newBuffer == NULL)
            {
                *blockSize += fBufferSize - newFilePos;
                if (*blockSize < 0)
                    *blockSize = 0;
                result = -0x2e;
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
        return -0x31;
    *filesize = fEndOfFile;
    return 0;
}

int MemFile::SetFileSize(int filesize)
{
    int result = 0;
    if (!ValidFile())
        result = -0x31;
    else if (!fWritable)
        result = -0x2d;
    else if (filesize < 0)
        result = -0x32;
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
        return -0x2f;
    if (GetCTGFileManager()->FileExists(name.c_str()))
        return -0x2b;
    return GetCTGFileManager()->CreateFile(name.c_str()) ? 0 : -0x2a;
}

int MemFile::Delete(const StringBuffer& name)
{
    if (ValidFile())
        return -0x2f;
    if (!GetCTGFileManager()->FileExists(name.c_str()))
        return -0x28;
    return GetCTGFileManager()->DeleteFile(name.c_str()) ? 0 : -0x27;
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
        return -0x2f;
    CTGFile* file = GetCTGFileManager()->OpenFile(name.c_str(), false);
    fWritable = true;
    fDirty = false;
    if (file == NULL)
        return -0x32;
    fFilename = name;
    fFilePos = 0;
    fEndOfFile = file->GetSize();
    fBufferSize = (fEndOfFile + 0x1000) & ~0xFFF;
    fBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(fBufferSize, 0x40, 0, 0);
    if (fBuffer == NULL)
    {
        GetCTGFileManager()->ReleaseFile(file);
        return -0x32;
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
        result = -0x31;
    }
    return result;
}

int MemFile::ReadBlock(void* dest_buffer, int* blockSize)
{
    int result = 0;
    if (!ValidFile())
        return -0x31;
    int maxBytes = fEndOfFile - fFilePos;
    if (maxBytes < 0)
    {
        result = -0x30;
        *blockSize = 0;
    }
    else
    {
        if (*blockSize > maxBytes)
        {
            *blockSize = maxBytes;
            result = -0x30;
        }
        memcpy(dest_buffer, fBuffer + fFilePos, *blockSize);
        fFilePos += *blockSize;
    }
    return result;
}

int MemFile::SetPos(int fromStart)
{
    if (!ValidFile())
        return -0x31;
    if (fromStart < 0)
        return -0x32;
    fFilePos = fromStart;
    return 0;
}

bool MemFile::ValidFile() { return fBuffer != NULL; }

int MemFile::Flush()
{
    if (!ValidFile())
        return -0x31;
    if (fWritable && fDirty)
    {
        CTGFile* file = GetCTGFileManager()->OpenFile(fFilename.c_str(), true);
        if (file == NULL)
        {
            if (GetCTGFileManager()->CreateFile(fFilename.c_str()))
            {
                file = GetCTGFileManager()->OpenFile(fFilename.c_str(), true);
            }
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
        return -0x31;
    name.erase();
    name.append(fFilename, -1);
    return 0;
}

void MemFile::SetFileName(const StringBuffer& name)
{
    fFilename.erase();
    fFilename.append(name, -1);
}
