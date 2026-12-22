#ifndef TARGET_GAME_LEVEL_E_BITARRAY2D_H
#define TARGET_GAME_LEVEL_E_BITARRAY2D_H

#include "common/base/e_standard_macros.h"

class BitArray2D;
class EFile;
class EStream;

class BitArray2D
{
public:
    BitArray2D() { Initialize(); }
    ~BitArray2D() { Deallocate(); }
    void SetOffsets(unsigned char xOffset, unsigned char yOffset)
    {
        m_xOffset = xOffset;
        m_yOffset = yOffset;
    }
    void ResizeSize(unsigned char xSize, unsigned char ySize)
    {
        Deallocate();
        Allocate(xSize, ySize);
    }
    void Initialize()
    {
        m_xOffset = 0;
        m_yOffset = 0;
        m_xSize = 0;
        m_ySize = 0;
        m_xByteCount = 0;
        m_ByteCount = 0;
        m_Data = NULL;
    }
    void Allocate(unsigned char xSize, unsigned char ySize)
    {
        m_xSize = xSize;
        m_ySize = ySize;

        m_xByteCount = (m_xSize + 7) >> 3;
        m_ByteCount = m_xByteCount * m_ySize;
        if (!m_ByteCount)
        {
            return;
        }

        m_Data = new unsigned char[m_ByteCount];
        for (unsigned int i = 0; i < m_ByteCount; i++)
        {
            m_Data[i] = 0;
        }
    }
    void Deallocate()
    {
        if (m_Data)
        {
            SAFE_DELETE_ARR(m_Data);
        }
        Initialize();
    }
    unsigned char GetXSize() const { return m_xOffset + m_xSize; }
    unsigned char GetYSize() const { return m_yOffset + m_ySize; }
    bool Get(unsigned char x, unsigned char y) const
    {
        unsigned int byteIndex;
        unsigned char bitMask;
        if (m_xOffset <= x && x < GetXSize() && m_yOffset <= y && y < GetYSize())
        {
            IndexAndMask(x, y, byteIndex, bitMask);
            return (m_Data[byteIndex] & bitMask) == bitMask;
        }
        return false;
    }
    void IndexAndMask(unsigned char x, unsigned char y, unsigned int& byteIndex, unsigned char& bitMask) const
    {
        unsigned char localY = y - m_yOffset;
        unsigned char localX = x - m_xOffset;
        bitMask = 1 << (localX & 7);
        byteIndex = (localX >> 3) + localY * m_xByteCount;
    }

    unsigned char m_xOffset;
    unsigned char m_yOffset;
    unsigned char m_xSize;
    unsigned char m_ySize;
    unsigned char* m_Data;
    unsigned int m_xByteCount;
    unsigned int m_ByteCount;
};

EStream& operator<<(EStream& s, const BitArray2D& d);
EStream& operator>>(EStream& s, BitArray2D& d);
EFile& operator>>(EFile& s, BitArray2D& d);

#endif
