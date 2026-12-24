#include "target/game/simulator/utility/bitgrid.h"
#include "target/game/simulator/utility/irect.h"

BitRow::BitRow() : m_bits(0) {}

BitRow::BitRow(int first, int last) : m_bits(0) { SetRange(first, last); }

void BitRow::Set(int bit) { m_bits |= (uint64_t)1 << bit; }

void BitRow::Clear(int bit) { m_bits &= ~((uint64_t)1 << bit); }

bool BitRow::IsSet(int bit) const
{
    if (m_bits & ((uint64_t)1 << bit))
    {
        return true;
    }
    return false;
}

BitRow& BitRow::operator|=(const BitRow& row)
{
    m_bits |= row.m_bits;
    return *this;
}

BitRow& BitRow::operator&=(const BitRow& row)
{
    m_bits &= row.m_bits;
    return *this;
}

BitRow& BitRow::operator<<=(int numBits)
{
    m_bits <<= numBits;
    return *this;
}

BitRow& BitRow::operator>>=(int numBits)
{
    m_bits >>= numBits;
    return *this;
}

void BitRow::Invert() { m_bits = ~m_bits; }

void BitRow::SetRange(int first, int last)
{
    if (first > last)
    {
        return;
    }

    int numBits = last - first + 1;
    uint64_t mask = ~(uint64_t)0 >> (kNumBits - numBits);
    m_bits |= mask << first;
}

BitRow& BitGrid::operator[](int y) { return m_rows[y]; }

const BitRow& BitGrid::operator[](int y) const { return m_rows[y]; }

void BitGrid::SetRect(const IRect& rect)
{
    BitRow mask(rect.left, rect.right - 1);
    for (int y = rect.top; y < rect.bottom; y++)
    {
        m_rows[y] |= mask;
    }
}

void BitGrid::ClearRect(const IRect& rect)
{
    BitRow mask(rect.left, rect.right - 1);
    mask.Invert();
    for (int y = rect.top; y < rect.bottom; y++)
    {
        m_rows[y] &= mask;
    }
}
