#ifndef COMMON_BASE_CORE_E_STRING_H
#define COMMON_BASE_CORE_E_STRING_H

#include <stddef.h>
#include "common/base/core/e_array.h"

class EStream;
#include <string.h>

class EString;
class TArrayDefaultAllocator;

static const int kMaxFileNameLength = 260;

class EString
{
public:
    EString() { SetToNull(); }

    EString(const char* szSource) { MakeCopy(szSource); }
    EString(const EString& s) { MakeCopy(s); }
    EString(int value)
    {
        SetToNull();
        Convert(value);
    }
    ~EString() { Deallocate(m_p); }
    void* operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }
    void operator delete(void* ptr) { MainHeap()->Free(ptr); }
    char* c_str() const { return m_p; }
    operator const char*() const { return m_p; }
    EString& operator=(const EString& s)
    {
        operator=(s.m_p);
        return *this;
    }
    void* operator new(size_t, void* p) { return p; }
    EString operator+(const char* sz) const { return EString(*this, sz); }
    EString(const char* szSource1, const char* szSource2);
    void SetToNull();
    void Deallocate(char* p);
    char* AllocBuffer(int nSize);
    void FreeBuffer(char* pBuf);
    bool GetNextTokenInString(const char* szDelimiters, unsigned int& nStartPos, unsigned int& nEndPos);
    int Tokenize(const char* szDelimiters, TArray<EString, TArrayDefaultAllocator>& arrayTokens);
    void MakeCopy(const char* szSource);

    EString& operator=(const char* szSource);

    int GetLength() const;
    EString& MakeUpper();
    EString& MakeLower();
    void Empty();
    int Compare(const char* sz) const;
    int CompareNoCase(const char* sz) const;
    EString Mid(int nFirst, int count) const;
    EString Left(int count) const;

    EString& operator+=(const char* sz);

    EString& Convert(int value);
    EString ExtractFilename() const;
    void AppendSlash();
    EString& MakeLegalFilename();
    EString& MakeLegalSymbolName();
    void ForwardToBackSlashes();
    static void ForwardToBackSlashes(char* sz);
    static void BackToForwardSlashes(char* sz);
    char* const Format(const char* pszFormat, ...);
    void Reserve(int nLength);
    EString operator+(const EString& s) const { return EString(m_p, s.m_p); }

    bool IsEmpty() const { return *m_p == 0; }

    static char m_null[1];

private:
    char* m_p;
};

inline bool operator==(const char* sz, const EString& s) { return s.Compare(sz) == 0; }
inline bool operator<(const char* sz, const EString& s) { return s.Compare(sz) > 0; }
inline EString operator+(const char* sz, const EString& s) { return EString(sz, s); }

EStream& operator<<(EStream& s, const EString& d);
EStream& operator>>(EStream& s, EString& d);

#endif
