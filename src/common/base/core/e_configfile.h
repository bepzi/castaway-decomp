#ifndef COMMON_BASE_CORE_E_CONFIGFILE_H
#define COMMON_BASE_CORE_E_CONFIGFILE_H

#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_string.h"

class EConfigFile
{
public:
    static const int kMaxLineLength = 4096;
    static const int kMaxValueLength = 128;

    bool Load(const char* pszFileName);
    bool Save(const char* pszFileName) const;
    void Merge(const EConfigFile& other, bool bOverwrite);
    void RemoveKey(const char* pszKey);
    EString GetString(const char* pszKey) const;
    void Print() const;
    bool SetString(const char* pszKey, const char* pszValue);
    void SetBool(const char* pszKey, bool bValue);
    bool GetBool(const char* pszKey) const;
    void SetInt(const char* pszKey, int value);
    void SetFloat(const char* pszKey, float fValue);
    int GetInt(const char* pszKey) const;
    float GetFloat(const char* pszKey) const;
    bool GetString(const char* pszKey, EString& value) const;
    void RemoveAll();
    void AddLine(const char* pszLine);

protected:
    static bool IsComment(const EString& line);
    EString* FindLine(const char* pszKey) const;

    TNodeList<EString*> m_lines;
};

#endif
