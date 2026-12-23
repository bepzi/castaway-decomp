#include <EABase/eabase.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "common/base/stdio/formatdata.h"
#include "common/base/stdio/ea_printf.h"
#include <limits.h>

// What a va_list parameter is: CodeWarrior's va_list is an array.
#if defined(EA_PLATFORM_REVOLUTION)
typedef __va_list_struct* VaListArgument;
#else
typedef va_list VaListArgument;
#endif

const int kNoPrecision = INT_MAX;
const int kMaxWidth = 512;
const int kMaxPrecision = 512;
const int kConversionBufferSize = kMaxPrecision + 8;
const int kFcvtBufferSize = 60;
const int kFloatExponentInfOrNaN = 0xFF;

struct SnprintfContext8
{
    char* m_pDestination;
    size_t m_count;
    size_t m_maxCount;
    bool m_bEnglish;
};

inline float modf(float x, float* iptr)
{
    double i;
    float r = (float)modf((double)x, &i);
    *iptr = (float)i;
    return r;
}

union __ieee_float_shape_type
{
    float value;
    struct
    {
        unsigned int sign : 1;
        unsigned int exponent : 8;
        unsigned int fraction : 23;
    } number;
    struct
    {
        unsigned int sign : 1;
        unsigned int exponent : 8;
        unsigned int quiet : 1;
        unsigned int fraction : 22;
    } nan;
    long p1;
};

extern "C"
{
    static char* local_fcvt(double value, int precision, int* dec, int* sign, char* pConversionBuffer)
    {
        float fval = value;
        float integer;
        float tmp;
        int neg = 0;
        int expcnt = 0;
        char* buf = pConversionBuffer;
        char* p = pConversionBuffer + (kFcvtBufferSize - 1);
        __ieee_float_shape_type ieeef;

        if (dec)
        {
            *dec = 0;
        }

        ieeef.value = value;
        if (ieeef.number.exponent == kFloatExponentInfOrNaN)
        {
            // POTENTIAL RETAIL BUG: *sign is not set
            if (ieeef.number.fraction)
            {
                buf[0] = 'N';
                buf[1] = 'A';
                buf[2] = 'N';
                buf[3] = 0;
                return buf;
            }

            buf[0] = 'I';
            buf[1] = 'N';
            buf[2] = 'F';
            buf[3] = 0;
            return buf;
        }

        if (fval < 0)
        {
            neg = 1;
            fval = -fval;
        }

        float fract = modf(fval, &integer);
        if (fval >= 1)
        {
            for (; integer; ++expcnt)
            {
                tmp = modf(integer / 10, &integer);
                *p-- = (int)((tmp + .01f) * 10) + '0';
            }
        }

        char* t = buf;
        *t++ = 0;
        buf = t;
        if (expcnt)
        {
            for (++p; expcnt--;)
            {
                *t++ = *p++;
            }
        }
        else
        {
            *t++ = '0';
        }
        if (precision > 0 && dec)
        {
            *dec = t - buf;
        }

        for (; precision && fract; --precision)
        {
            fract = modf(fract * 10, &tmp);
            *t++ = (int)tmp + '0';
        }

        if (fract)
        {
            char* scan = t - 1;
            modf(fract * 10, &tmp);
            if (tmp > 4)
            {
                for (;; --scan)
                {
                    if (*scan == '.')
                    {
                        --scan;
                    }
                    if (++*scan <= '9')
                    {
                        break;
                    }

                    *scan = '0';
                    if (scan == buf)
                    {
                        *--scan = '1';
                        --buf;
                        break;
                    }
                }
            }
            else if (neg)
            {
                for (;; --scan)
                {
                    if (scan <= buf)
                    {
                        break;
                    }

                    if (*scan == '.')
                    {
                        --scan;
                    }
                    if (*scan != '0')
                    {
                        break;
                    }

                    if (scan == buf)
                    {
                        neg = 0;
                    }
                }
            }
        }

        for (; precision--;)
        {
            *t++ = '0';
        }
        *t = 0;

        if (sign)
        {
            *sign = neg != 0;
        }
        return buf;
    }
}

static bool StringWriter8(const char* pData, size_t nCount, void* pContext8)
{
    SnprintfContext8* const pSnprintfContext8 = (SnprintfContext8*)pContext8;
    if (pSnprintfContext8->m_count + nCount > pSnprintfContext8->m_maxCount)
    {
        nCount = pSnprintfContext8->m_maxCount - pSnprintfContext8->m_count;
    }

    if (pSnprintfContext8->m_pDestination)
    {
        memcpy(pSnprintfContext8->m_pDestination + pSnprintfContext8->m_count, pData, nCount);
    }
    pSnprintfContext8->m_count += nCount;
    return true;
}

static bool StringWriter16To8(const char* pData, size_t nCount, void* pContext8)
{
    SnprintfContext8* const pSnprintfContext8 = (SnprintfContext8*)pContext8;
    if (pSnprintfContext8->m_count + nCount > pSnprintfContext8->m_maxCount)
    {
        nCount = pSnprintfContext8->m_maxCount - pSnprintfContext8->m_count;
    }

    if (pSnprintfContext8->m_pDestination)
    {
        const char* pSrc = pData;
        char* pDest = pSnprintfContext8->m_pDestination + pSnprintfContext8->m_count;
        for (unsigned int i = 0; i < nCount; i++)
        {
            *pDest++ = pSrc[1];
            pSrc += 2;
        }
    }
    pSnprintfContext8->m_count += nCount;
    return true;
}

static char* ReadFormat8(const char* pFormat, FormatData* pFormatData, VaListArgument* hArguments)
{
    FormatData fd;
    const char* pFormatCurrent = pFormat;
    char c = *++pFormatCurrent;

    fd.m_alignment = kAlignmentRight;
    fd.m_sign = kSignMinus;
    fd.m_bAlternativeForm = false;
    fd.m_width = 0;
    fd.m_precision = kNoPrecision;
    fd.m_modifier = kModifierNone;
    fd.m_type = 0;

    if (c == '%')
    {
        fd.m_type = '%';
        *pFormatData = fd;
        return (char*)pFormatCurrent + 1;
    }

    for (;; c = *++pFormatCurrent)
    {
        switch (c)
        {
            case '-':
                fd.m_alignment = kAlignmentLeft;
                break;
            case '+':
                fd.m_sign = kSignMinusPlus;
                break;
            case ' ':
                if (fd.m_sign != kSignMinusPlus)
                {
                    fd.m_sign = kSignSpace;
                }
                break;
            case '#':
                fd.m_bAlternativeForm = true;
                break;
            case '0':
                if (fd.m_alignment != kAlignmentLeft)
                {
                    fd.m_alignment = kAlignmentZeroFill;
                }
                break;
            default:
                goto flags_done;
        }
    }
flags_done:

    if (c == '*')
    {
        // POTENTIAL RETAIL BUG: should set the width
        fd.m_precision = va_arg(*hArguments, int);
        if (fd.m_precision < 0)
        {
            fd.m_alignment = kAlignmentLeft;
            fd.m_precision = -fd.m_precision;
        }
        c = *++pFormatCurrent;
    }
    else
    {
        while ((unsigned int)(c - '0') < 10)
        {
            fd.m_width = fd.m_width * 10 + (c - '0');
            c = *++pFormatCurrent;
        }
    }

    if (fd.m_width > kMaxWidth)
    {
        *pFormatData = fd;
        return (char*)pFormatCurrent + 1;
    }

    if (c == '.')
    {
        if ((c = *++pFormatCurrent) == '*')
        {
            fd.m_precision = va_arg(*hArguments, int);
            if (fd.m_precision < 0)
            {
                fd.m_precision = 0;
            }
            c = *++pFormatCurrent;
        }
        else
        {
            fd.m_precision = 0;
            while ((unsigned int)(c - '0') < 10)
            {
                fd.m_precision = fd.m_precision * 10 + (c - '0');
                c = *++pFormatCurrent;
            }
        }
    }

    if (fd.m_precision > kMaxPrecision && fd.m_precision != kNoPrecision)
    {
        *pFormatData = fd;
        return (char*)pFormatCurrent + 1;
    }

    bool bModifierPresent = true;
    switch (c)
    {
        case 'h':
            if (pFormatCurrent[1] == 'h')
            {
                fd.m_modifier = kModifierChar;
                c = *++pFormatCurrent;
            }
            else
            {
                fd.m_modifier = kModifierShort;
            }
            break;

        case 'l':
            if (pFormatCurrent[1] == 'l')
            {
                fd.m_modifier = kModifierLongLong;
                c = *++pFormatCurrent;
            }
            else
            {
                fd.m_modifier = kModifierLong;
            }
            break;

        case 'j':
            fd.m_modifier = kModifierMax_t;
            break;
        case 'z':
            fd.m_modifier = kModifierSize_t;
            break;
        case 't':
            fd.m_modifier = kModifierPtrdiff_t;
            break;
        case 'L':
            fd.m_modifier = kModifierLongDouble;
            break;

        case 'I':
            if ((c = pFormatCurrent[1]) == '8')
            {
                fd.m_modifier = kModifierInt8;
                pFormatCurrent += 1;
            }
            else if (c == '1' && (c = pFormatCurrent[2]) == '6')
            {
                fd.m_modifier = kModifierInt16;
                pFormatCurrent += 2;
            }
            else if (pFormatCurrent[1] == '3' && (c = pFormatCurrent[2]) == '2')
            {
                fd.m_modifier = kModifierInt32;
                pFormatCurrent += 2;
            }
            else if (pFormatCurrent[1] == '6' && (c = pFormatCurrent[2]) == '4')
            {
                fd.m_modifier = kModifierInt64;
                pFormatCurrent += 2;
            }
            else if (pFormatCurrent[1] == '1' && pFormatCurrent[2] == '2' && (c = pFormatCurrent[3]) == '8')
            {
                fd.m_modifier = kModifierInt128;
                pFormatCurrent += 3;
            }
            else
            {
                *pFormatData = fd;
                return (char*)pFormatCurrent + 1;
            }
            break;

        default:
            bModifierPresent = false;
            break;
    }

    if (bModifierPresent)
    {
        c = *++pFormatCurrent;
    }

    fd.m_type = c;
    switch (c)
    {
        case 'b':
        case 'd':
        case 'i':
        case 'u':
        case 'o':
        case 'x':
        case 'X':
            if (fd.m_precision == kNoPrecision)
            {
                fd.m_precision = 1;
            }
            else if (fd.m_alignment == kAlignmentZeroFill)
            {
                fd.m_alignment = kAlignmentRight;
            }
            break;

        case 'g':
        case 'G':
            if (fd.m_precision == kNoPrecision)
            {
                fd.m_precision = 1;
            }
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'a':
        case 'A':
            if (fd.m_precision == kNoPrecision)
            {
                fd.m_precision = 6;
            }
            break;

        case 'p':
            fd.m_modifier = kModifierInt32;
            fd.m_precision = 1;
            fd.m_type = 'x';
            fd.m_bAlternativeForm = true;
            break;

        case 'c':
        case 'C':
        case 's':
        case 'S':
            if (fd.m_modifier == kModifierShort)
            {
                fd.m_modifier = kModifierChar;
            }
            else if (fd.m_modifier == kModifierLong)
            {
                fd.m_modifier = kModifierWChar;
            }
            else if (c == 's' || c == 'c')
            {
                fd.m_modifier = kModifierChar;
            }
            else
            {
                fd.m_modifier = kModifierWChar;
            }
            break;
    }

    *pFormatData = fd;
    return (char*)pFormatCurrent + 1;
}

static char* WriteLong(const FormatData& fd, long lValue, char* pBufferEnd)
{
    unsigned long ulValue = lValue;
    unsigned int nBase;
    unsigned int nShift = 0;
    unsigned int nAnd = 0;
    Sign sign = kSignNone;
    char* pCurrent = pBufferEnd;
    int nDigitCount = 0;
    int nDigitCountSum = fd.m_precision;
    bool bNegative = false;

    *--pCurrent = 0;

    // POTENTIAL RETAIL BUG: negative values print nothing
    if (lValue > 0 || nDigitCountSum > 0 || fd.m_bAlternativeForm)
    {
        switch (fd.m_type)
        {
            case 'b':
                nBase = 2;
                nShift = 1;
                nAnd = 1;
                break;
            case 'o':
                nBase = 8;
                nShift = 3;
                nAnd = 7;
                break;
            case 'd':
            default:
                sign = fd.m_sign;
                nBase = 10;
                if (lValue < 0)
                {
                    ulValue = -lValue;
                    bNegative = true;
                }
                break;
            case 'u':
                nBase = 10;
                break;
            case 'x':
            case 'X':
                nBase = 16;
                nShift = 4;
                nAnd = 15;
                break;
        }

        do
        {
            int nDigit;
            if (nBase == 10)
            {
                nDigit = ulValue % nBase;
                ulValue /= nBase;
            }
            else
            {
                nDigit = ulValue & nAnd;
                ulValue >>= nShift;
            }

            if (nDigit < 10)
            {
                nDigit = '0' + nDigit;
            }
            else
            {
                nDigit -= 10;
                if (fd.m_type == 'x')
                {
                    nDigit = 'a' + nDigit;
                }
                else
                {
                    nDigit = 'A' + nDigit;
                }
            }
            *--pCurrent = nDigit;
            ++nDigitCount;
        } while (ulValue > 0);

        if (nBase == 8 && fd.m_bAlternativeForm && *pCurrent != '0')
        {
            *--pCurrent = '0';
            ++nDigitCount;
        }

        if (fd.m_alignment == kAlignmentZeroFill)
        {
            if (bNegative || sign)
            {
                nDigitCountSum = fd.m_width - 1;
            }
            else if (fd.m_bAlternativeForm && (nBase == 2 || nBase == 16))
            {
                nDigitCountSum = fd.m_width - 2;
            }
            else
            {
                nDigitCountSum = fd.m_width;
            }
        }

        while (nDigitCount < nDigitCountSum)
        {
            *--pCurrent = '0';
            ++nDigitCount;
        }

        if (bNegative)
        {
            *--pCurrent = '-';
        }
        else if (fd.m_sign == kSignMinusPlus)
        {
            *--pCurrent = '+';
        }
        else if (fd.m_sign == kSignSpace)
        {
            *--pCurrent = ' ';
        }
        else if (fd.m_bAlternativeForm && (nBase == 2 || nBase == 16))
        {
            *--pCurrent = fd.m_type;
            *--pCurrent = '0';
        }
    }

    return pCurrent;
}

static char* WriteLongLong(const FormatData& fd, int64_t lValue, char* pBufferEnd)
{
    uint64_t ulValue = lValue;
    unsigned int nBase;
    unsigned int nShift = 0;
    unsigned int nAnd = 0;
    Sign sign = kSignNone;
    char* pCurrent = pBufferEnd;
    int nDigitCount = 0;
    int nDigitCountSum = fd.m_precision;
    bool bNegative = false;

    *--pCurrent = 0;

    // POTENTIAL RETAIL BUG: negative values print nothing
    if (lValue > 0 || nDigitCountSum > 0 || fd.m_bAlternativeForm)
    {
        switch (fd.m_type)
        {
            case 'b':
                nBase = 2;
                nShift = 1;
                nAnd = 1;
                break;
            case 'o':
                nBase = 8;
                nShift = 3;
                nAnd = 7;
                break;
            case 'd':
            default:
                sign = fd.m_sign;
                nBase = 10;
                if (lValue < 0)
                {
                    ulValue = (uint64_t)-lValue;
                    bNegative = true;
                }
                break;
            case 'u':
                nBase = 10;
                break;
            case 'x':
            case 'X':
                nBase = 16;
                nShift = 4;
                nAnd = 15;
                break;
        }

        do
        {
            int nDigit;
            if (nBase == 10)
            {
                nDigit = ulValue % nBase;
                ulValue /= nBase;
            }
            else
            {
                nDigit = ulValue & nAnd;
                ulValue >>= nShift;
            }

            if (nDigit < 10)
            {
                nDigit = '0' + nDigit;
            }
            else
            {
                nDigit -= 10;
                if (fd.m_type == 'x')
                {
                    nDigit = 'a' + nDigit;
                }
                else
                {
                    nDigit = 'A' + nDigit;
                }
            }
            *--pCurrent = nDigit;
            ++nDigitCount;
        } while (ulValue > 0);

        if (nBase == 8 && fd.m_bAlternativeForm && *pCurrent != '0')
        {
            *--pCurrent = '0';
            ++nDigitCount;
        }

        if (fd.m_alignment == kAlignmentZeroFill)
        {
            if (bNegative || sign)
            {
                nDigitCountSum = fd.m_width - 1;
            }
            else if (fd.m_bAlternativeForm && (nBase == 2 || nBase == 16))
            {
                nDigitCountSum = fd.m_width - 2;
            }
            else
            {
                nDigitCountSum = fd.m_width;
            }
        }

        while (nDigitCount < nDigitCountSum)
        {
            *--pCurrent = '0';
            ++nDigitCount;
        }

        if (bNegative)
        {
            *--pCurrent = '-';
        }
        else if (fd.m_sign == kSignMinusPlus)
        {
            *--pCurrent = '+';
        }
        else if (fd.m_sign == kSignSpace)
        {
            *--pCurrent = ' ';
        }
        else if (fd.m_bAlternativeForm && (nBase == 2 || nBase == 16))
        {
            *--pCurrent = fd.m_type;
            *--pCurrent = '0';
        }
    }

    return pCurrent;
}

static char* WriteDouble(const FormatData& fd, double dValue, char* pBufferEnd8)
{
    char* pCurrent;
    int nDecimalPoint;
    int nSign;
    char* pBufferFcvt;
    char* pResult8 = NULL;
    // POTENTIAL RETAIL BUG: can overflow
    char fcvtConversionBuffer[kFcvtBufferSize];

    if (fd.m_precision <= kConversionBufferSize)
    {
        pBufferFcvt = local_fcvt(dValue, fd.m_precision, &nDecimalPoint, &nSign, fcvtConversionBuffer);

        for (char* pCurrent8 = pBufferFcvt; pCurrent8 < pBufferFcvt + 4; ++pCurrent8)
        {
            if (*pCurrent8 == 'n' || *pCurrent8 == 'N')
            {
                *--pBufferEnd8 = 0;
                if (fd.m_type >= 'a')
                {
                    *--pBufferEnd8 = 'n';
                    *--pBufferEnd8 = 'a';
                    *--pBufferEnd8 = 'n';
                }
                else
                {
                    *--pBufferEnd8 = 'N';
                    *--pBufferEnd8 = 'A';
                    *--pBufferEnd8 = 'N';
                }
                if (nSign)
                {
                    *--pBufferEnd8 = '-';
                }
                return pBufferEnd8;
            }

            if (*pCurrent8 == 'i' || *pCurrent8 == 'I')
            {
                *--pBufferEnd8 = 0;
                if (fd.m_type >= 'a')
                {
                    *--pBufferEnd8 = 'f';
                    *--pBufferEnd8 = 'n';
                    *--pBufferEnd8 = 'i';
                }
                else
                {
                    *--pBufferEnd8 = 'F';
                    *--pBufferEnd8 = 'N';
                    *--pBufferEnd8 = 'I';
                }
                if (nSign)
                {
                    *--pBufferEnd8 = '-';
                }
                return pBufferEnd8;
            }
        }

        pCurrent = pBufferEnd8;
        *--pCurrent = 0;

        switch (fd.m_type)
        {
            case 'e':
            case 'E':
            case 'f':
            case 'F':
            case 'g':
            case 'G':
            {
                if (nDecimalPoint > 0)
                {
                    char* pBufferFract = pBufferFcvt + nDecimalPoint;
                    int fractSize = strlen(pBufferFract);
                    pCurrent -= fractSize;
                    memcpy(pCurrent, pBufferFract, fractSize);
                    *pBufferFract = 0;
                }

                *--pCurrent = '.';
                int intSize = strlen(pBufferFcvt);
                pCurrent -= intSize;
                memcpy(pCurrent, pBufferFcvt, intSize);

                if (nSign)
                {
                    *--pCurrent = '-';
                }
                else if (fd.m_sign == kSignMinusPlus)
                {
                    *--pCurrent = '+';
                }
                else if (fd.m_sign == kSignSpace)
                {
                    *--pCurrent = ' ';
                }

                if (fd.m_alignment == kAlignmentRight)
                {
                    for (int nWidth = pBufferEnd8 - pCurrent; nWidth < fd.m_width; nWidth++)
                    {
                        *--pCurrent = ' ';
                    }
                }

                pResult8 = pCurrent;
                break;
            }
        }
    }

    return pResult8;
}

#pragma push
#ifdef FORCE_WII_MATCH
#pragma inline_max_total_size(820)
#endif
static int VprintfCore8(bool (*pWriteFunction8)(const char*, size_t, void*),
                        void* pWriteFunctionContext8,
                        const char* pFormat,
                        va_list arguments)
{
    const char* pFormatCurrent = pFormat;
    FormatData fd;
    int nWriteCountSum;
    int nWriteCountCurrent;
    char vprintfConversionBuffer[kConversionBufferSize];
    char* pBuffer8 = vprintfConversionBuffer;
    char* const pBufferEnd8 = vprintfConversionBuffer + kConversionBufferSize;
    char* pBufferData8 = NULL;
    long lValue;
    unsigned long ulValue;

    fd.m_alignment = kAlignmentRight;
    fd.m_sign = kSignMinus;
    fd.m_bAlternativeForm = false;
    fd.m_width = 0;
    fd.m_precision = kNoPrecision;
    fd.m_modifier = kModifierNone;
    fd.m_type = 0;

    nWriteCountSum = 0;
    lValue = 0;
    ulValue = 0;
    int64_t llValue = 0;
    uint64_t ullValue = 0;

    while (*pFormatCurrent)
    {
        const char* pFormatSpec = pFormatCurrent;
        while (*pFormatSpec && *pFormatSpec != '%')
        {
            ++pFormatSpec;
        }

        int nWriteCount = pFormatSpec - pFormatCurrent;
        if (nWriteCount)
        {
            if (!pWriteFunction8(pFormatCurrent, nWriteCount, pWriteFunctionContext8))
            {
                return -1;
            }
            nWriteCountSum += nWriteCount;
            pFormatCurrent = pFormatSpec;
        }

        if (!*pFormatSpec)
        {
            continue;
        }

        pFormatCurrent = ReadFormat8(pFormatSpec, &fd, &arguments);
        switch (fd.m_type)
        {
            case 'd':
            case 'i':
                if (fd.m_modifier == kModifierLongLong)
                {
                    llValue = va_arg(arguments, int64_t);
                }
                else if (fd.m_modifier == kModifierLong || fd.m_modifier == kModifierLongDouble)
                {
                    lValue = va_arg(arguments, long);
                }
                else if (fd.m_modifier == kModifierInt64)
                {
                    fd.m_modifier = kModifierLongLong;
                    llValue = va_arg(arguments, int64_t);
                }
                else if (fd.m_modifier == kModifierInt128)
                {
                    // POTENTIAL RETAIL BUG: read but never printed
                    va_arg(arguments, int64_t);
                    llValue = va_arg(arguments, int64_t);
                }
                else
                {
                    lValue = va_arg(arguments, int);
                }

                if (fd.m_modifier == kModifierLongLong)
                {
                    pBufferData8 = WriteLongLong(fd, llValue, pBufferEnd8);
                    if (!pBufferData8)
                    {
                        goto format_error;
                    }
                }
                else
                {
                    pBufferData8 = WriteLong(fd, lValue, pBufferEnd8);
                    if (!pBufferData8)
                    {
                        goto format_error;
                    }
                }
                nWriteCount = pBufferEnd8 - pBufferData8 - 1;
                break;

            case 'b':
            case 'o':
            case 'u':
            case 'x':
            case 'X':
                if (fd.m_modifier == kModifierLong)
                {
                    ulValue = va_arg(arguments, unsigned long);
                }
                else if (fd.m_modifier == kModifierLongLong)
                {
                    ullValue = va_arg(arguments, uint64_t);
                }
                else if (fd.m_modifier == kModifierInt64)
                {
                    fd.m_modifier = kModifierLongLong;
                    ullValue = va_arg(arguments, uint64_t);
                }
                else if (fd.m_modifier == kModifierInt128)
                {
                    // POTENTIAL RETAIL BUG: read but never printed
                    va_arg(arguments, uint64_t);
                    ullValue = va_arg(arguments, uint64_t);
                }
                else
                {
                    ulValue = va_arg(arguments, unsigned int);
                }

                if (fd.m_modifier == kModifierLongLong)
                {
                    pBufferData8 = WriteLongLong(fd, ullValue, pBufferEnd8);
                    if (!pBufferData8)
                    {
                        goto format_error;
                    }
                }
                else
                {
                    pBufferData8 = WriteLong(fd, ulValue, pBufferEnd8);
                    if (!pBufferData8)
                    {
                        goto format_error;
                    }
                }
                nWriteCount = pBufferEnd8 - pBufferData8 - 1;
                break;

            case 'e':
            case 'E':
            case 'f':
            case 'F':
            case 'g':
            case 'G':
            case 'a':
            case 'A':
            {
                double ldValue = va_arg(arguments, double);
                pBufferData8 = WriteDouble(fd, ldValue, pBufferEnd8);
                if (!pBufferData8)
                {
                    goto format_error;
                }
                nWriteCount = pBufferEnd8 - pBufferData8 - 1;
                break;
            }

            case 's':
            case 'S':
                if (fd.m_modifier == kModifierWChar)
                {
                    pBufferData8 = va_arg(arguments, char*);
                    if (!pBufferData8)
                    {
                        pBufferData8 = "(null)";
                    }

                    if (fd.m_precision != kNoPrecision)
                    {
                        const char* pBufferCurrent = pBufferData8;
                        const char* const pBufferMax = pBufferData8 + fd.m_precision;
                        while (pBufferCurrent[1] && pBufferCurrent < pBufferMax)
                        {
                            pBufferCurrent += 2;
                        }
                        nWriteCount = (pBufferCurrent - pBufferData8) / 2;
                    }
                    else
                    {
                        const char* pBufferCurrent = pBufferData8;
                        while (pBufferCurrent[1])
                        {
                            pBufferCurrent += 2;
                        }
                        nWriteCount = (pBufferCurrent - pBufferData8) / 2;
                    }
                }
                else
                {
                    pBufferData8 = va_arg(arguments, char*);
                    if (!pBufferData8)
                    {
                        pBufferData8 = "(null)";
                    }

                    if (fd.m_precision != kNoPrecision)
                    {
                        const char* pBufferCurrent8 = pBufferData8;
                        const char* const pBufferMax8 = pBufferData8 + fd.m_precision;
                        while (*pBufferCurrent8 && pBufferCurrent8 < pBufferMax8)
                        {
                            ++pBufferCurrent8;
                        }
                        nWriteCount = pBufferCurrent8 - pBufferData8;
                    }
                    else
                    {
                        const char* pBufferCurrent8 = pBufferData8;
                        while (*pBufferCurrent8)
                        {
                            ++pBufferCurrent8;
                        }
                        nWriteCount = pBufferCurrent8 - pBufferData8;
                    }
                }
                break;

            case 'n':
            {
                pBufferData8 = va_arg(arguments, char*);
                switch (fd.m_modifier)
                {
                    case kModifierChar:
                        *pBufferData8 = nWriteCountSum;
                        break;
                    case kModifierShort:
                        *(short*)pBufferData8 = nWriteCountSum;
                        break;
                    case kModifierLong:
                        *(long*)pBufferData8 = nWriteCountSum;
                        break;
                    case kModifierLongLong:
                        *(int64_t*)pBufferData8 = nWriteCountSum;
                        break;
                    case kModifierNone:
                    default:
                        *(int*)pBufferData8 = nWriteCountSum;
                        break;
                }
                continue;
            }

            case 'c':
                pBufferData8 = pBuffer8;
                vprintfConversionBuffer[0] = va_arg(arguments, int);
                nWriteCount = 1;
                break;

            case '%':
                vprintfConversionBuffer[0] = '%';
                pBufferData8 = pBuffer8;
                nWriteCount = 1;
                break;

            case 0:
            default:
            format_error:
                nWriteCount = pFormatCurrent - pFormatSpec;
                nWriteCountSum += nWriteCount;
                if (nWriteCount && !pWriteFunction8(pFormatSpec, nWriteCount, pWriteFunctionContext8))
                {
                    return -1;
                }
                continue;
        }

        nWriteCountCurrent = nWriteCount;
        if (fd.m_alignment != kAlignmentLeft)
        {
            char nFill;
            if (fd.m_alignment == kAlignmentZeroFill)
            {
                nFill = '0';
                if (pBufferData8 && (*pBufferData8 == '+' || *pBufferData8 == '-' || *pBufferData8 == ' '))
                {
                    if (!pWriteFunction8(pBufferData8, 1, pWriteFunctionContext8))
                    {
                        return -1;
                    }
                    --nWriteCount;
                    ++pBufferData8;
                }
            }
            else
            {
                nFill = ' ';
            }

            while (nWriteCountCurrent < fd.m_width)
            {
                if (!pWriteFunction8(&nFill, 1, pWriteFunctionContext8))
                {
                    return -1;
                }
                ++nWriteCountCurrent;
            }
        }

        if (nWriteCount)
        {
            if (fd.m_type == 'S' && fd.m_modifier == kModifierWChar)
            {
                if (!StringWriter16To8(pBufferData8, nWriteCount, pWriteFunctionContext8))
                {
                    return -1;
                }
            }
            else if (!pWriteFunction8(pBufferData8, nWriteCount, pWriteFunctionContext8))
            {
                return -1;
            }
        }

        if (fd.m_alignment == kAlignmentLeft)
        {
            static const char nSpace = ' ';
            while (nWriteCountCurrent < fd.m_width)
            {
                if (!pWriteFunction8(&nSpace, 1, pWriteFunctionContext8))
                {
                    return -1;
                }
                ++nWriteCountCurrent;
            }
        }

        nWriteCountSum += nWriteCountCurrent;
    }

    return nWriteCountSum;
}
#pragma pop

int Vsnprintf(char* pDestination, size_t n, const char* pFormat, va_list arguments)
{
    SnprintfContext8 sc;
    sc.m_pDestination = pDestination;
    sc.m_count = 0;
    sc.m_maxCount = n;
    sc.m_bEnglish = false;
    int nRequiredLength = VprintfCore8(StringWriter8, &sc, pFormat, arguments);

    if (pDestination && nRequiredLength >= 0)
    {
        if ((size_t)nRequiredLength < n)
        {
            pDestination[nRequiredLength] = 0;
        }
        else
        {
            pDestination[n - 1] = 0; // POTENTIAL RETAIL BUG: n can be 0
        }
    }

    return nRequiredLength;
}

int Printf(const char* pFormat, ...)
{
    char printfTemp[512];
    va_list arguments;
    va_start(arguments, pFormat);
    return Vsnprintf(printfTemp, sizeof(printfTemp), pFormat, arguments);
}

int Sprintf(char* pDestination, const char* pFormat, ...)
{
    va_list arguments;
    va_start(arguments, pFormat);
    return Vsnprintf(pDestination, INT_MAX, pFormat, arguments);
}

int Snprintf(char* pDestination, size_t n, const char* pFormat, ...)
{
    va_list arguments;
    va_start(arguments, pFormat);
    return Vsnprintf(pDestination, n, pFormat, arguments);
}

int Vsprintf(char* pDestination, const char* pFormat, va_list arguments)
{ return Vsnprintf(pDestination, INT_MAX, pFormat, arguments); }

static bool IsSpace(const char c)
{
    if (c == ' ' || c == '\t' || c == '\n' || (unsigned char)(c - '\f') <= 1u)
    {
        return true;
    }
    return false;
}

static float local_atof(const char* s, const char** end)
{
    float result = 0.0f;
    float sign = 1.0f;
    while (IsSpace(*s))
    {
        s++;
    }

    if (*s == '-')
    {
        sign = -1.0f;
        s++;
    }

    char c;
    while ((c = *s) >= '0' && c <= '9')
    {
        result = 10.0f * result + (float)(c - '0');
        s++;
    }

    if (*s == '.')
    {
        float digit = 0.1f;
        s++;
        while ((c = *s) >= '0' && c <= '9')
        {
            result += digit * (float)(c - '0');
            digit *= 0.1f;
            s++;
        }
    }

    if (end)
    {
        *end = s;
    }
    return result * sign;
}

static int local_atoi(const char* s, const char** end)
{
    int result = 0;
    int sign = 1;
    while (IsSpace(*s))
    {
        s++;
    }

    if (*s == '-')
    {
        sign = -1;
        s++;
    }

    char c;
    while ((c = *s) >= '0' && c <= '9')
    {
        result = c + result * 10 - '0';
        s++;
    }

    if (end)
    {
        *end = s;
    }
    return result * sign;
}

float AtoF(const char* s) { return local_atof(s, NULL); }

int AtoI(const char* s) { return local_atoi(s, NULL); }

int Sscanf(const char* pSrc, const char* pFormat, ...)
{
    float* pFloat;
    int* pInt;
    char* pChar8;
    char c;
    va_list arguments;
    va_start(arguments, pFormat);
    const char* p = pFormat;
    int count = 0;
    const char* pNextChar;

    while (*p)
    {
        for (; (c = *p) != 0; p++)
        {
            if (IsSpace(c))
            {
                continue;
            }
            if (c == '%')
            {
                break;
            }
            if (c != *pSrc)
            {
                return count;
            }

            if (*pSrc)
            {
                pSrc++;
            }
        }
        if (c == 0)
        {
            return count;
        }

        if (p[1] != 'c' && p[1] != 'C' && (p[1] < '0' || p[1] > '9'))
        {
            while ((c = *pSrc) != 0)
            {
                if (!IsSpace(c))
                {
                    break;
                }
                pSrc++;
            }
        }

        switch (p[1])
        {
            case 'e':
            case 'f':
            case 'g':
                pFloat = va_arg(arguments, float*);
                *pFloat = local_atof(pSrc, &pNextChar);
                count++;
                pSrc = pNextChar;
                break;

            case 'x':
            {
                int val = 0;
                while ((c = *pSrc) != 0)
                {
                    if (c >= 'a' && c <= 'f')
                    {
                        val = c + (val << 4) - 'a' + 10;
                    }
                    else if (c >= 'A' && c <= 'F')
                    {
                        val = c + (val << 4) - 'A' + 10;
                    }
                    else if (c >= '0' && c <= '9')
                    {
                        val = c + (val << 4) - '0';
                    }
                    else
                    {
                        break;
                    }
                    pSrc++;
                }

                pInt = va_arg(arguments, int*);
                count++;
                *pInt = val;
                break;
            }

            case 'd':
            case 'i':
                pInt = va_arg(arguments, int*);
                *pInt = local_atoi(pSrc, &pNextChar);
                count++;
                pSrc = pNextChar;
                break;

            case 's':
            {
                char* p8 = va_arg(arguments, char*);
                if (!p8)
                {
                    break;
                }

                while ((c = *pSrc) != 0)
                {
                    if (IsSpace(c))
                    {
                        break;
                    }
                    *p8++ = c;
                    pSrc++;
                }
                *p8 = 0;
                count++;
                break;
            }

            default:
                return count;
        }

        p += 2;
    }

    return count;
}
