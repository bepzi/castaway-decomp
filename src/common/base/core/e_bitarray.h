#ifndef COMMON_BASE_CORE_E_BITARRAY_H
#define COMMON_BASE_CORE_E_BITARRAY_H

class EStream;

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
    EBitArray(const EBitArray& src);
    EBitArray& operator=(const EBitArray& src);
    bool operator==(const EBitArray& src) const;
    void Deallocate();
    void RemoveAll() { Deallocate(); }
    void SetBit(unsigned int pos, bool bit);
    void SetBit(unsigned int pos) { SetBit(pos, true); }
    void ClearBit(unsigned int pos) { SetBit(pos, false); }
    void SetAllBits(bool bit);
    void Invert();
    EBitArray operator~() const;
    EBitArray operator&(const EBitArray& src) const;
    EBitArray operator|(const EBitArray& src) const;
    void Add(bool bit);
    void SetGrowBy(int growBy);
    void SetSize(int size, int allocSize);
    void Trim();
    void SetRange(int pos, int nBits, bool bit);
    void Copy(int pos, const EBitArray& src, int srcPos, int nBits);
    void Insert(int pos, const EBitArray& src);
    void Remove(int pos, int nBits);
    void Replace(int pos, int nBits, const EBitArray& src);
    int GetElementCount() const;
    void Write(EStream& s) const;
    void Read(EStream& s);
    static int GetBitsRequired(unsigned int value);
    static int GetSignedBitsRequired(int value);
    int GetSize() const { return m_size; }
    bool IsEmpty() const { return m_size == 0; }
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
    float GetFloat(int pos) const { return BitsToFloat(GetBits(pos, kNumFloatBits)); }
    void ToggleBit(unsigned int pos) { SetBit(pos, !GetBit(pos)); }
    void CopyBit(unsigned int dest, unsigned int src) { SetBit(dest, GetBit(src)); }
    bool operator[](int pos) const { return GetBit(pos); }
    void SetSize(int size) { SetSize(size, 0); }
    void Grow() { SetSize(m_size, m_allocSize + m_growBy); }
    void Reserve(int allocSize)
    {
        if (allocSize > m_allocSize)
        {
            SetSize(m_size, allocSize);
        }
    }

protected:
    unsigned int* m_p;
    int m_size;
    int m_allocSize;
    int m_growBy;
};

#endif
