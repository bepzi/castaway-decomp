#ifndef COMMON_BASE_CORE_E_STRING2_H
#define COMMON_BASE_CORE_E_STRING2_H

#include "common/base/core/e_string.h"

class EString2
{
public:
    static const int kMaxConvertLength = 4096;

public:
    EString2() { SetToNull(); }
    EString2(const unsigned short* szSource) { MakeCopy(szSource); }
    EString2(const EString2& s) { MakeCopy(s.m_p); }
    ~EString2() { Deallocate(m_p); }
    const unsigned short* c_str() const { return m_p; }
    operator const unsigned short*() const { return m_p; }
    EString2& operator=(const EString2& s)
    {
        operator=(s.m_p);
        return *this;
    }
    EString2 operator+(const unsigned short* sz) const { return EString2(m_p, sz); }
    explicit EString2(unsigned short c);
    EString2(const unsigned short* szSource1, const unsigned short* szSource2);
    void SetToNull();
    void Deallocate(unsigned short* p);
    unsigned short* AllocBuffer(int nLength);
    void FreeBuffer(unsigned short* pBuf);
    static int StrLenC16(const unsigned short* pChar);
    void MakeCopy(const unsigned short* szSource);
    EString2& operator=(const unsigned short* szSource);
    int GetLength() const;
    EString2& MakeUpper();
    EString2& MakeLower();
    void Empty();
    bool operator==(const unsigned short* sz) const;
    bool operator==(const char* sz) const;
    int Compare(const unsigned short* sz) const;
    int Compare(const char* sz) const;
    EString2 Mid(int nFirst, int count) const;
    EString2 Left(int count) const;
    EString2 Right(int count) const;
    EString2& operator+=(const unsigned short* sz);
    EString2& operator+=(const char* sz);
    EString2& TrimRight(unsigned short c);
    void Replace(int nIndex, int count, const unsigned short* sz);
    void Delete(int nIndex, int count);
    void Insert(int nIndex, const unsigned short* sz);
    EString2& Prepend(const unsigned short* sz);
    void Replace(const unsigned short* szOld, const unsigned short* szNew);
    EString2& Insert(int nIndex, const char* sz);
    int ReverseFind(unsigned short c) const;
    void StripFilename();
    EString2 ExtractExtension() const;
    EString2& Convert(int value);
    void Replace(unsigned short cOld, unsigned short cNew);
    EString2& Convert(const char* sz);
    EString2& Convert(float fValue);

    static unsigned short m_null[1];

protected:
    unsigned short* m_p;
};

#endif
