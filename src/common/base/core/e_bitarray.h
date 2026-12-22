#ifndef COMMON_BASE_CORE_E_BITARRAY_H
#define COMMON_BASE_CORE_E_BITARRAY_H

static const int kNumFloatBits = 32;

inline float BitsToFloat(unsigned int bits) { return *(float*)&bits; }

enum ESplineControl
{
    E_SPLINE_CONTROL_A = 0,
    E_SPLINE_CONTROL_B = 1
};

class EBitArray
{
public:
    virtual ~EBitArray() { Deallocate(); }
    virtual void* AllocateMemory(unsigned long size);
    virtual void FreeMemory(void* ptr);
    EBitArray();
    void Deallocate();
    void SetGrowBy(int growBy);
    void SetSize(int size, int allocSize);
    void Trim();
    int GetElementCount() const;
    bool GetBit(unsigned int pos) const
    {
        if (pos >= m_size)
        {
            return false;
        }
        return (m_p[pos >> 5] & (1 << (pos & 31))) != 0;
    }
    unsigned int GetBits(int pos, int nBits) const
    {
        if (nBits)
        {
            int bit = pos & 31;
            int end = pos + nBits;
            unsigned int lastWord = (unsigned int)(end - 1) >> 5;
            int word = pos >> 5;

            if (word == lastWord)
            {
                unsigned int mask = (1 << nBits) - 1;
                if (mask)
                {
                    return (m_p[word] >> bit) & mask;
                }
                return m_p[word];
            }

            unsigned int mask = (1 << (end & 31)) - 1;
            return ((mask & m_p[lastWord]) << (32 - bit)) | (m_p[word] >> bit);
        }
        return 0;
    }
    int GetSignedBits(int pos, int nBits) const
    {
        if (nBits)
        {
            unsigned int n = nBits - 1;
            if (GetBit(pos + n))
            {
                return GetBits(pos, n) | ~((1 << n) - 1);
            }
            return GetBits(pos, n);
        }
        return 0;
    }

protected:
    unsigned int* m_p;
    int m_size;
    int m_allocSize;
    int m_growBy;
};

#endif
