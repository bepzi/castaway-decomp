#ifndef TARGET_GAME_SIMULATOR_UTILITY_MEMFILE_H
#define TARGET_GAME_SIMULATOR_UTILITY_MEMFILE_H

#include "target/game/simulator/utility/stringbuffer.h"

class StringBuffer;

class MemFile
{
public:
    static const int kBufferAlign = 64;

private:
    StackString<kMaxPathLength> fFilename;
    bool fWritable;
    bool fDirty;
    unsigned char* fBuffer;
    unsigned int fBufferSize;
    unsigned int fFilePos;
    unsigned int fEndOfFile;

public:
    virtual ~MemFile();
    bool Writable() const { return fWritable; }
    int WriteBlock(const void* src_buffer, int* blockSize);
    int GetFileSize(int* filesize);
    int SetFileSize(int filesize);
    int Create(const StringBuffer& name);
    int Delete(const StringBuffer& name);
    MemFile();
    int Open(const StringBuffer& name);
    int Close();
    int ReadBlock(void* dest_buffer, int* blockSize);
    int SetPos(int fromStart);
    bool ValidFile();
    int Flush();
    int GetFileName(StringBuffer& name);
    void SetFileName(const StringBuffer& name);
};

#endif
