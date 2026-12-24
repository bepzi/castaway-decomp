#ifndef COMMON_BASE_CORE_E_FIXEDSTRING_H
#define COMMON_BASE_CORE_E_FIXEDSTRING_H

#include <string.h>

class EFixedString
{
public:
    EFixedString(void* pBuffer, int bufferLength, bool bClear) { Init(pBuffer, bufferLength, bClear); }
    void Init(void* pBuffer, int bufferLength, bool);
    ~EFixedString();
    EFixedString& MakeCopy(const char* szSource);
    EFixedString& operator=(const EFixedString& s) { return MakeCopy(s.m_p); }
    EFixedString& MakeUpper();
    int FindNoCase(const char* szString) const;
    void Remove(EFixedString& scratch, char c);
    int Find(char c) const
    {
        int i = 0;
        for (const char* p = m_p; *p; i++, p++)
        {
            if (*p == c)
            {
                return i;
            }
        }
        return -1;
    }
    int ReverseFind(char c) const
    {
        int len = strlen(m_p);
        int i = len - 1;
        for (const char* p = &m_p[len - 1]; i >= 0; i--, p--)
        {
            if (*p == c)
            {
                return i;
            }
        }
        return -1;
    }
    void ExtractExtension(EFixedString& ret) const;
    static bool CharsEqualNoCase(char a, char b);
    operator char*() const { return m_p; }

private:
    char* m_p;
    int m_bufferLength;
};

template <int N>
class TString : public EFixedString
{
public:
    TString() : EFixedString(m_szBuffer, N, true) {}
    TString(const char* szSource) : EFixedString(m_szBuffer, N, true) { MakeCopy(szSource); }
    void Remove(char c)
    {
        TString<N> scratch;
        EFixedString::Remove(scratch, c);
    }
    TString<N> ExtractExtension() const
    {
        TString<N> ret;
        EFixedString::ExtractExtension(ret);
        return TString<N>((char*)ret);
    }

private:
    char m_szBuffer[N];
};

extern char* _fixedStringNull;

#endif
