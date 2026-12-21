#ifndef COMMON_BASE_STDIO_FORMATDATA_H
#define COMMON_BASE_STDIO_FORMATDATA_H

enum Alignment
{
    kAlignmentLeft = 0,
    kAlignmentRight = 1,
    kAlignmentZeroFill = 2
};

enum Modifier
{
    kModifierNone = 0,
    kModifierChar = 1,
    kModifierShort = 2,
    kModifierLong = 3,
    kModifierLongLong = 4,
    kModifierMax_t = 5,
    kModifierSize_t = 6,
    kModifierPtrdiff_t = 7,
    kModifierLongDouble = 8,
    kModifierWChar = 9,
    kModifierInt8 = 10,
    kModifierInt16 = 11,
    kModifierInt32 = 12,
    kModifierInt64 = 13,
    kModifierInt128 = 14
};

enum Sign
{
    kSignNone = 0,
    kSignMinus = 1,
    kSignMinusPlus = 2,
    kSignSpace = 3
};

struct FormatData
{
    Alignment m_alignment;
    Sign m_sign;
    bool m_bAlternativeForm;
    int m_width;
    int m_precision;
    Modifier m_modifier;
    int m_type;
};

#endif
