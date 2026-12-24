#ifndef COMMON_BASE_CORE_E_MEMORYSTREAM_H
#define COMMON_BASE_CORE_E_MEMORYSTREAM_H

#include "common/base/core/e_storage.h"
#include "common/base/core/e_array.h"

class TArrayDefaultAllocator;

class EMemoryReadStream : public EStream
{
public:
    EMemoryReadStream(unsigned char* pData) : m_pData(pData), m_pos(0) {}
    virtual int GetPos() const { return m_pos; }
    virtual int Read(void* pDest, int size);
    virtual int Write(const void*, int) { return 0; }

protected:
    unsigned char* m_pData;
    unsigned int m_pos;
};

class EMemoryBufferWriteStream : public EStream
{
public:
    virtual int GetPos() const { return m_pos; }
    virtual int Read(void*, int) { return 0; }
    virtual int Write(const void* pSrc, int size);

protected:
    unsigned char* m_pData;
    unsigned int m_pos;
};

class EMemoryWriteStream : public EStream
{
public:
    static const int kBlockSize = 4096;

public:
    EMemoryWriteStream() { m_pos = 0; }
    unsigned char& operator[](unsigned int i)
    {
        unsigned char* p = m_blocks[(int)i / kBlockSize];
        return p[i & (kBlockSize - 1)];
    }
    unsigned char* CopyData()
    {
        unsigned char* p = (unsigned char*)MainHeap()->MallocWrapper(m_pos, 0);
        if (p)
        {
            for (unsigned int i = 0; i < m_pos; i++)
            {
                p[i] = (*this)[i];
            }
        }
        return p;
    }
    void WriteRange(EStream& s, int offset, int size) const
    {
        while (size)
        {
            const unsigned char* p = m_blocks[offset / kBlockSize] + (offset & (kBlockSize - 1));
            int chunk = kBlockSize - (offset & (kBlockSize - 1));
            if (size < chunk)
            {
                chunk = size;
            }

            s.Write(p, chunk);
            offset += chunk;
            size -= chunk;
        }
    }
    unsigned char operator[](unsigned int i) const;
    virtual ~EMemoryWriteStream();
    virtual int GetPos() const { return m_pos; }
    virtual int Read(void*, int) { return 0; }
    virtual int Write(const void* pSrc, int size);

protected:
    unsigned int m_pos;
    TArray<unsigned char*, TArrayDefaultAllocator> m_blocks;

private:
    friend class EStream;
};

#endif
