#ifndef COMMON_BASE_CORE_E_BITARRAY_H
#define COMMON_BASE_CORE_E_BITARRAY_H

static const int kNumFloatBits = 32;
static const int kNumKeyframeCountBits = 20;
static const int kNumBitCountBits = 5;

inline float BitsToFloat(unsigned int bits) { return *(float*)&bits; }

enum ESplineControl
{
    E_SPLINE_CONTROL_A = 0,
    E_SPLINE_CONTROL_B = 1
};

class EBitArray
{
public:
    enum
    {
        kElementShift = 5,
        kBitsPerElement = 1 << kElementShift,
        kBitsPerByte = 8,
        kDefaultGrowBy = 4096
    };

public:
    virtual ~EBitArray() { Deallocate(); }
    virtual void* AllocateMemory(unsigned long size);
    virtual void FreeMemory(void* ptr);
    EBitArray();
    void Deallocate();
    void SetBit(unsigned int pos, bool bit);
    void ClearBit(unsigned int pos) { SetBit(pos, false); }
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

        unsigned int bit = pos % kBitsPerElement;
        return (m_p[pos / kBitsPerElement] & (1 << bit)) != 0;
    }
    unsigned int GetBits(int pos, int nBits) const
    {
        if (nBits)
        {
            int bit = pos & (kBitsPerElement - 1);
            int end = pos + nBits;
            unsigned int lastWord = (unsigned int)(end - 1) / kBitsPerElement;
            int word = pos >> kElementShift;

            if (word == lastWord)
            {
                unsigned int mask = (1 << nBits) - 1;
                return mask ? (m_p[word] >> bit) & mask : m_p[word];
            }

            unsigned int mask = (1 << (end & (kBitsPerElement - 1))) - 1;
            return ((m_p[lastWord] & mask) << (kBitsPerElement - bit)) | (m_p[word] >> bit);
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
                return ~((1 << n) - 1) | GetBits(pos, n);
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
