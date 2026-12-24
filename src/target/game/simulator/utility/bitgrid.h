#ifndef TARGET_GAME_SIMULATOR_UTILITY_BITGRID_H
#define TARGET_GAME_SIMULATOR_UTILITY_BITGRID_H

#include <EABase/eabase.h>

class IRect;

class BitRow
{
public:
    static const int kNumBits = 64;

    BitRow();
    BitRow(int first, int last);
    void Set(int bit);
    void Clear(int bit);
    bool IsSet(int bit) const;
    BitRow& operator|=(const BitRow& row);
    BitRow& operator&=(const BitRow& row);
    BitRow& operator<<=(int numBits);
    BitRow& operator>>=(int numBits);
    void Invert();
    void SetRange(int first, int last);

private:
    uint64_t m_bits;
};

class BitGrid
{
public:
    static const int kNumRows = 64;

    BitRow& operator[](int y);
    const BitRow& operator[](int y) const;
    void SetRect(const IRect& rect);
    void ClearRect(const IRect& rect);

private:
    BitRow m_rows[kNumRows];
};

#endif
