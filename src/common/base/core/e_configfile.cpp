#include "common/base/core/e_configfile.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/base/e_standard_trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool EConfigFile::Load(const char* pszFileName)
{
    EFile* pFile = NULL;
    if (!_eorFileSys.Create(pFile, pszFileName, "r", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0))
    {
        return false;
    }

    RemoveAll();

    EString line;
    char buffer[kMaxLineLength];
    int bytesRead;
    do
    {
        bytesRead = pFile->Read(buffer, sizeof(buffer));
        for (int i = 0; i < bytesRead; i++)
        {
            if (buffer[i] == '\n')
            {
                AddLine(line);
                line.Empty();
            }
            else if (buffer[i] != '\r')
            {
                line += buffer[i];
            }
        }
    } while (bytesRead == sizeof(buffer));
    if (!line.IsEmpty())
    {
        AddLine(line);
    }

    _eorFileSys.Destroy(pFile);
    return true;
}

bool EConfigFile::Save(const char* pszFileName) const
{
    EFile* pFile = NULL;
    if (!_eorFileSys.Create(pFile, pszFileName, "w", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0))
    {
        return false;
    }

    bool bSuccess = true;
    for (NLIteratorPtrType* i = m_lines.Head(); m_lines.IsValid(i); i = m_lines.Next(i))
    {
        char szLine[kMaxLineLength];
        sprintf(szLine, "%s\r\n", m_lines.GetData(i)->c_str());
        size_t length = strlen(szLine);
        bSuccess = pFile->Write(szLine, length) == length && bSuccess;
    }

    _eorFileSys.Destroy(pFile);
    return bSuccess;
}

EString* EConfigFile::FindLine(const char* pszKey) const
{
    int keyLength = strlen(pszKey);
    for (NLIteratorPtrType* i = m_lines.Head(); m_lines.IsValid(i); i = m_lines.Next(i))
    {
        EString* pLine = m_lines.GetData(i);
        // POTENTIAL RETAIL BUG: also finds a longer key that starts with pszKey
        if (strncmp(*pLine, pszKey, keyLength) == 0)
        {
            return pLine;
        }
    }
    return NULL;
}

void EConfigFile::Merge(const EConfigFile& other, bool bOverwrite)
{
    for (NLIteratorPtrType* i = other.m_lines.Head(); m_lines.IsValid(i); i = m_lines.Next(i))
    {
        const EString& line = *m_lines.GetData(i);
        const char* pszValue = strchr(line, '=');
        if (!IsComment(line) && pszValue)
        {
            EString key = line.Left(pszValue - line.c_str());
            if (bOverwrite || !FindLine(key))
            {
                SetString(key, pszValue + 1);
            }
        }
    }
}

void EConfigFile::RemoveKey(const char* pszKey)
{
    int keyLength = strlen(pszKey);
    for (NLIteratorPtrType* i = m_lines.Head(); m_lines.IsValid(i); i = m_lines.Next(i))
    {
        const EString& line = *m_lines.GetData(i);
        if (strncmp(line, pszKey, keyLength) == 0 && line.c_str()[keyLength] == '=')
        {
            m_lines.Delete(i);
            return;
        }
    }
}

EString EConfigFile::GetString(const char* pszKey) const
{
    EString* pLine = FindLine(pszKey);
    if (!pLine)
    {
        return EString();
    }
    return EString(pLine->c_str() + strlen(pszKey) + 1);
}

void EConfigFile::Print() const
{
    for (NLIteratorPtrType* i = m_lines.Head(); m_lines.IsValid(i); i = m_lines.Next(i))
    {
        EORDbgTrace("%s\r\n", m_lines.GetData(i)->c_str());
    }
}

bool EConfigFile::SetString(const char* pszKey, const char* pszValue)
{
    EString* pLine = FindLine(pszKey);
    if (!pLine)
    {
        pLine = new EString;
        m_lines.AddTail(pLine);
    }

    char szLine[kMaxLineLength];
    sprintf(szLine, "%s=%s", pszKey, pszValue);
    *pLine = szLine;
    return true;
}

void EConfigFile::SetBool(const char* pszKey, bool bValue)
{
    char szValue[kMaxValueLength];
    sprintf(szValue, "%c", '0' + bValue);
    SetString(pszKey, szValue);
}

bool EConfigFile::GetBool(const char* pszKey) const
{
    EString value;
    if (GetString(pszKey, value))
    {
        return value.Compare("true") == 0 || value.Compare("1") == 0 || value.Compare("True") == 0;
    }
    return false;
}

void EConfigFile::SetInt(const char* pszKey, int value)
{
    char szValue[kMaxValueLength];
    sprintf(szValue, "%d", value);
    SetString(pszKey, szValue);
}

void EConfigFile::SetFloat(const char* pszKey, float fValue)
{
    char szValue[kMaxValueLength];
    sprintf(szValue, "%f", fValue);
    SetString(pszKey, szValue);
}

int EConfigFile::GetInt(const char* pszKey) const
{
    EString value;
    if (GetString(pszKey, value))
    {
        return atoi(value);
    }
    return -1;
}

float EConfigFile::GetFloat(const char* pszKey) const
{
    EString value;
    if (GetString(pszKey, value))
    {
        return (float)atof(value);
    }
    return -1.0f;
}

bool EConfigFile::GetString(const char* pszKey, EString& value) const
{
    EString* pLine = FindLine(pszKey);
    if (!pLine)
    {
        return false;
    }
    value = pLine->c_str() + strlen(pszKey) + 1;
    return true;
}

void EConfigFile::RemoveAll() { m_lines.DeleteAll(); }

void EConfigFile::AddLine(const char* pszLine) { m_lines.AddTail(new EString(pszLine)); }

bool EConfigFile::IsComment(const EString& line) { return strncmp(line, "# ", 2) == 0; }
