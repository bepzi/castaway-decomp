#ifndef COMMON_BASE_CORE_E_STRINGTABLENOCASE_H
#define COMMON_BASE_CORE_E_STRINGTABLENOCASE_H

#include "common/base/core/e_checksum.h"
#include "common/base/core/e_string.h"

class STNCIteratorPtrType;

struct EStringTableNoCaseNode
{
    EStringTableNoCaseNode* pNext;
    unsigned int value;
    EString key;
};

class EStringTableNoCase
{
public:
    EStringTableNoCase();
    EStringTableNoCase(const EStringTableNoCase& s);
    EStringTableNoCase& operator=(const EStringTableNoCase& s);
    ~EStringTableNoCase();
    unsigned int GetValue(const char* key, unsigned int defaultValue) const;
    void SetValues(const EStringTableNoCase& s);
    STNCIteratorPtrType* Insert(const char* key, unsigned int value, bool bAllowDuplicates);
    STNCIteratorPtrType* Next(STNCIteratorPtrType* i) const;
    void RemoveValue(unsigned int value);
    void SetTableSize(int tableSize);
    STNCIteratorPtrType* InsertNew(unsigned int hash, const char* key, unsigned int value);
    STNCIteratorPtrType* Find(unsigned int hash, const char* key) const;
    STNCIteratorPtrType* SetValue(const char* key, unsigned int value);
    void AutoSizeTable();
    void RemoveAll();
    void InitTable(int tableSize);
    bool Remove(const char* key);
    bool operator==(const EStringTableNoCase& s) const;
    STNCIteratorPtrType* Find(const char* key, unsigned int* pValue) const;
    void Remove(STNCIteratorPtrType* i);
    unsigned int& operator[](const char* key);
    STNCIteratorPtrType* Head() const;
    EStringTableNoCase& operator+=(const EStringTableNoCase& s);
    int GetSize() const { return m_count; }
    static unsigned int Hash(const char* key) { return EChecksum::ComputeLower(key); }
    static const char* GetKey(STNCIteratorPtrType* i) { return ((EStringTableNoCaseNode*)i)->key; }
    static unsigned int GetValue(STNCIteratorPtrType* i) { return ((EStringTableNoCaseNode*)i)->value; }

protected:
    EStringTableNoCaseNode** m_table;
    unsigned int m_tableSize;
    int m_count;
};

#endif
