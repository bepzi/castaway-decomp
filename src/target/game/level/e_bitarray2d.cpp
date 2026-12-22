#include "target/game/level/e_bitarray2d.h"

static const unsigned short kBitArray2DVersion = 1;

EStream& operator<<(EStream& s, const BitArray2D& d)
{
    s << kBitArray2DVersion;
    s << d.m_xOffset;
    s << d.m_yOffset;
    s << d.m_xSize;
    s << d.m_ySize;

    for (unsigned int i = 0; i < d.m_ByteCount; i++)
    {
        s << d.m_Data[i];
    }

    return s;
}

EStream& operator>>(EStream& s, BitArray2D& d)
{
    unsigned short version;
    unsigned char xOffset;
    unsigned char yOffset;
    unsigned char xSize;
    unsigned char ySize;

    s >> version;
    s >> xOffset;
    s >> yOffset;
    d.SetOffsets(xOffset, yOffset);

    s >> xSize;
    s >> ySize;
    d.ResizeSize(xSize, ySize);

    for (unsigned int i = 0; i < d.m_ByteCount; i++)
    {
        s >> d.m_Data[i];
    }

    return s;
}

EFile& operator>>(EFile& s, BitArray2D& d)
{
    unsigned short version;
    unsigned char xOffset;
    unsigned char yOffset;
    unsigned char xSize;
    unsigned char ySize;

    s.Read(&version, sizeof(version));
    s.Read(&xOffset, 1);
    s.Read(&yOffset, 1);
    s.Read(&xSize, 1);
    s.Read(&ySize, 1);

    d.ResizeSize(xSize, ySize);
    d.SetOffsets(xOffset, yOffset);
    if (d.m_ByteCount)
    {
        s.Read(d.m_Data, d.m_ByteCount);
    }

    return s;
}
