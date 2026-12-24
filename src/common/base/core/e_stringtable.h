#ifndef COMMON_BASE_CORE_E_STRINGTABLE_H
#define COMMON_BASE_CORE_E_STRINGTABLE_H

#include "common/base/core/e_checksum.h"
#include "common/base/core/e_string.h"

class STIteratorPtrType;

struct EStringTableNode
{
    EStringTableNode* pNext;
    unsigned int value;
    EString key;
};

class EStringTable
{
public:
    EStringTable();
    EStringTable(const EStringTable& s);
    EStringTable& operator=(const EStringTable& s);
    ~EStringTable();
    unsigned int GetValue(const char* key, unsigned int defaultValue) const;
    void SetValues(const EStringTable& s);
    STIteratorPtrType* Insert(const char* key, unsigned int value, bool bAllowDuplicates);
    STIteratorPtrType* Next(STIteratorPtrType* i) const;
    void RemoveValue(unsigned int value);
    void SetTableSize(int tableSize);
    STIteratorPtrType* InsertNew(unsigned int hash, const char* key, unsigned int value);
    STIteratorPtrType* Find(unsigned int hash, const char* key) const;
    STIteratorPtrType* SetValue(const char* key, unsigned int value);
    void AutoSizeTable();
    void RemoveAll();
    void InitTable(int tableSize);
    bool Remove(const char* key);
    bool operator==(const EStringTable& s) const;
    STIteratorPtrType* Find(const char* key, unsigned int* pValue) const;
    void Remove(STIteratorPtrType* i);
    unsigned int& operator[](const char* key);
    STIteratorPtrType* Head() const;
    EStringTable& operator+=(const EStringTable& s);
    int GetSize() const { return m_count; }
    static unsigned int Hash(const char* key) { return EChecksum::Compute(key); }
    static const char* GetKey(STIteratorPtrType* i) { return ((EStringTableNode*)i)->key; }
    static unsigned int GetValue(STIteratorPtrType* i) { return ((EStringTableNode*)i)->value; }

protected:
    EStringTableNode** m_table;
    unsigned int m_tableSize;
    int m_count;
};

#endif
