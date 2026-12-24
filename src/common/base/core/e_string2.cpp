#include "common/base/core/e_string2.h"
#include "common/base/core/e_string.h"
#include "common/base/core/wcharutil.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>

unsigned short _estring2Error[8] = { '<', 'e', 'r', 'r', 'o', 'r', '>' };
unsigned short EString2::m_null[1] = { 0 };

EString2::EString2(unsigned short c)
{
    unsigned short sz[2];
    sz[0] = c;
    sz[1] = 0;
    MakeCopy(sz);
}

EString2::EString2(const unsigned short* szSource1, const unsigned short* szSource2)
{
    int len1 = szSource1 ? StrLenC16(szSource1) : 0;
    int len2 = szSource2 ? StrLenC16(szSource2) : 0;
    int len = len1 + len2;
    if (len == 0)
    {
        SetToNull();
        return;
    }

    unsigned short* pData = AllocBuffer(len);
    if (!pData)
    {
        m_p = _estring2Error;
        return;
    }

    memcpy(pData, szSource1, len1 * sizeof(*pData));
    memcpy(pData + len1, szSource2, len2 * sizeof(*pData));
    pData[len] = 0;
    m_p = pData;
}

void EString2::SetToNull() { m_p = m_null; }

void EString2::Deallocate(unsigned short* p)
{
    if (p != m_null && p != _estring2Error)
    {
        FreeBuffer(p);
    }
}

unsigned short* EString2::AllocBuffer(int nLength)
{ return (unsigned short*)MainHeap()->MallocWrapper((nLength + 1) * sizeof(unsigned short), 0); }

void EString2::FreeBuffer(unsigned short* pBuf) { MainHeap()->Free(pBuf); }

void EString2::MakeCopy(const unsigned short* szSource)
{
    int len = StrLenC16(szSource);
    if (len == 0)
    {
        SetToNull();
        return;
    }

    unsigned short* p = AllocBuffer(len);
    if (!p)
    {
        m_p = _estring2Error;
        return;
    }

    memcpy(p, szSource, (len + 1) * sizeof(*p));
    m_p = p;
}

int EString2::GetLength() const { return StrLenC16(m_p); }

int EString2::StrLenC16(const unsigned short* pChar)
{
    if (!pChar)
    {
        return 0;
    }
    int count = 0;
    while (*pChar)
    {
        count++;
        pChar++;
    }
    return count;
}

EString2& EString2::operator+=(const char* sz)
{
    if (sz == NULL)
    {
        return *this;
    }

    unsigned short szBuffer[kMaxConvertLength + 1];
    CopyCharStrToWString(sz, szBuffer, kMaxConvertLength + 1);
    EString2 t(m_p, szBuffer);
    *this = t;
    return *this;
}

EString2& EString2::MakeUpper()
{
    for (unsigned short* c = m_p; *c; c++)
    {
        if (*c >= 'a' && *c <= 'z')
        {
            *c -= 'a' - 'A';
        }
    }
    return *this;
}

EString2& EString2::MakeLower()
{
    for (unsigned short* c = m_p; *c; c++)
    {
        if (*c >= 'A' && *c <= 'Z')
        {
            *c += 'a' - 'A';
        }
    }
    return *this;
}

void EString2::Empty()
{
    Deallocate(m_p);
    SetToNull();
}

EString2& EString2::operator=(const unsigned short* szSource)
{
    unsigned short* pOld = m_p;
    MakeCopy(szSource);
    Deallocate(pOld);
    return *this;
}

bool EString2::operator==(const unsigned short* sz) const
{
    for (int i = 0; m_p[i] || sz[i]; i++)
    {
        if (m_p[i] != sz[i])
        {
            return false;
        }
    }
    return true;
}

bool EString2::operator==(const char* sz) const
{
    for (int i = 0; m_p[i] || sz[i]; i++)
    {
        if (m_p[i] != sz[i])
        {
            return false;
        }
    }
    return true;
}

int EString2::Compare(const char* sz) const
{
    const unsigned short* p = m_p;
    while (*p && *sz)
    {
        if (*p != *sz)
        {
            return *p - *sz;
        }
        p++;
        sz++;
    }
    if (*p == 0)
    {
        return *sz ? -1 : 0;
    }
    return 1;
}

EString2 EString2::Mid(int nFirst, int count) const
{
    if (count == -1)
    {
        return EString2(m_p + nFirst);
    }
    return EString2(m_p + nFirst).Left(count);
}

EString2 EString2::Left(int count) const
{
    count = count < 0 ? 0 : (count > StrLenC16(m_p) ? StrLenC16(m_p) : count);
    EString2 t(*this);
    t.m_p[count] = 0;
    return t;
}

EString2 EString2::Right(int count) const
{
    int length = StrLenC16(m_p);
    return EString2(count < length ? m_p + length - count : m_p);
}

EString2& EString2::operator+=(const unsigned short* sz)
{
    EString2 t = *this + sz;
    *this = t;
    return *this;
}

EString2& EString2::TrimRight(unsigned short c)
{
    int length = GetLength();
    while (length > 0 && m_p[length - 1] == c)
    {
        length--;
    }
    m_p[length] = 0;
    return *this;
}

void EString2::Replace(int nIndex, int count, const unsigned short* sz)
{
    int length = GetLength();
    if (nIndex + count > length)
    {
        count = length - nIndex;
    }

    int insertLength = StrLenC16(sz);
    unsigned short* p = AllocBuffer(length - count + insertLength);
    if (p)
    {
        memcpy(p, m_p, nIndex * sizeof(*p));
        memcpy(p + nIndex, sz, insertLength * sizeof(*p));
        ewcscpy(p + nIndex + insertLength, m_p + nIndex + count);
        Deallocate(m_p);
        m_p = p;
    }
}

void EString2::Delete(int nIndex, int count) { Replace(nIndex, count, m_null); }

void EString2::Insert(int nIndex, const unsigned short* sz) { Replace(nIndex, 0, sz); }

EString2& EString2::Prepend(const unsigned short* sz)
{
    Replace(0, 0, sz);
    return *this;
}

void EString2::Replace(const unsigned short* szOld, const unsigned short* szNew)
{
    int nOldLength = StrLenC16(szOld);
    if (nOldLength == 0)
    {
        return;
    }

    int nNewLength = StrLenC16(szNew);
    const unsigned short* p = ewcsstr(m_p, szOld);
    while (p)
    {
        int nIndex = p - m_p;
        Replace(nIndex, nOldLength, szNew);
        p = ewcsstr(m_p + nIndex + nNewLength, szOld);
    }
}

EString2& EString2::Insert(int nIndex, const char* sz)
{
    if (sz == NULL)
    {
        return *this;
    }

    unsigned short szBuffer[kMaxConvertLength + 1];
    CopyCharStrToWString(sz, szBuffer, kMaxConvertLength + 1);
    Insert(nIndex, szBuffer);
    return *this;
}

int EString2::ReverseFind(unsigned short c) const
{
    int nIndex = -1;
    for (int i = 0; m_p[i]; i++)
    {
        if (m_p[i] == c)
        {
            nIndex = i;
        }
    }
    return nIndex;
}

void EString2::StripFilename()
{
    int nSlash = ReverseFind('\\');
    *this = Left(nSlash + 1);
}

EString2 EString2::ExtractExtension() const
{
    int nDot = ReverseFind('.');
    int nSlash = ReverseFind('\\');
    if (nDot <= nSlash)
    {
        return EString2();
    }
    return Mid(nDot, -1);
}

EString2& EString2::Convert(int value)
{
    unsigned short szBuffer[32];
    IntToWString(value, szBuffer, 32, 0);
    *this = szBuffer;
    return *this;
}

void EString2::Replace(unsigned short cOld, unsigned short cNew)
{
    for (int i = 0; m_p[i]; i++)
    {
        if (m_p[i] == cOld)
        {
            m_p[i] = cNew;
        }
    }
}

EString2& EString2::Convert(const char* sz)
{
    Deallocate(m_p);
    int length = strlen(sz);
    m_p = AllocBuffer(length);
    if (m_p)
    {
        CopyCharStrToWString(sz, m_p, length + 1);
    }
    else
    {
        m_p = _estring2Error;
    }
    return *this;
}

EString2& EString2::Convert(float fValue)
{
    char szBuffer[64];
    Snprintf(szBuffer, sizeof(szBuffer), "%f", fValue);
    szBuffer[sizeof(szBuffer) - 1] = 0;
    return Convert(szBuffer);
}

int EString2::Compare(const unsigned short* sz) const
{
    for (const unsigned short* p = m_p;; p++, sz++)
    {
        if (!*p || *p != *sz)
        {
            return *p - *sz;
        }
    }
}
