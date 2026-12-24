#include "common/base/core/e_stringtablenocase.h"
#include <string.h>

EStringTableNoCase::EStringTableNoCase() : m_table(NULL), m_tableSize(0), m_count(0) {}

EStringTableNoCase::EStringTableNoCase(const EStringTableNoCase& s) : m_table(NULL), m_tableSize(0), m_count(0)
{
    SetTableSize(s.m_tableSize);
    *this += s;
}

EStringTableNoCase& EStringTableNoCase::operator=(const EStringTableNoCase& s)
{
    RemoveAll();
    *this += s;
    return *this;
}

EStringTableNoCase::~EStringTableNoCase()
{
    RemoveAll();
    MainHeap()->Free(m_table);
}

unsigned int EStringTableNoCase::GetValue(const char* key, unsigned int defaultValue) const
{
    unsigned int value;
    if (Find(key, &value))
    {
        return value;
    }
    return defaultValue;
}

void EStringTableNoCase::SetValues(const EStringTableNoCase& s)
{
    for (STNCIteratorPtrType* i = s.Head(); i; i = s.Next(i))
    {
        SetValue(GetKey(i), GetValue(i));
    }
}

STNCIteratorPtrType* EStringTableNoCase::Insert(const char* key, unsigned int value, bool bAllowDuplicates)
{
    unsigned int hash = Hash(key);
    STNCIteratorPtrType* i = NULL;
    if (!bAllowDuplicates)
    {
        i = Find(hash, key);
    }
    if (!i)
    {
        i = InsertNew(hash, key, value);
    }
    return i;
}

STNCIteratorPtrType* EStringTableNoCase::Next(STNCIteratorPtrType* i) const
{
    EStringTableNoCaseNode* pNode = (EStringTableNoCaseNode*)i;
    if (pNode->pNext)
    {
        return (STNCIteratorPtrType*)pNode->pNext;
    }

    for (unsigned int index = Hash(pNode->key) % m_tableSize + 1; index < m_tableSize; index++)
    {
        if (m_table[index])
        {
            return (STNCIteratorPtrType*)m_table[index];
        }
    }
    return NULL;
}

void EStringTableNoCase::RemoveValue(unsigned int value)
{
    STNCIteratorPtrType* i = Head();
    while (i)
    {
        STNCIteratorPtrType* next = Next(i);
        if (GetValue(i) == value)
        {
            Remove(i);
        }
        i = next;
    }
}

void EStringTableNoCase::SetTableSize(int tableSize)
{
    if (tableSize == m_tableSize)
    {
        return;
    }

    EStringTableNoCaseNode** oldTable = m_table;
    unsigned int oldTableSize = m_tableSize;
    InitTable(tableSize);

    while (oldTableSize--)
    {
        EStringTableNoCaseNode* pNode = oldTable[oldTableSize];
        while (pNode)
        {
            EStringTableNoCaseNode* pNext = pNode->pNext;
            EStringTableNoCaseNode*& pHead = m_table[Hash(pNode->key) % tableSize];
            pNode->pNext = pHead;
            pHead = pNode;
            pNode = pNext;
        }
    }
    MainHeap()->Free(oldTable);
}

STNCIteratorPtrType* EStringTableNoCase::InsertNew(unsigned int hash, const char* key, unsigned int value)
{
    EStringTableNoCaseNode* pNode = new EStringTableNoCaseNode;
    if (!pNode)
    {
        return NULL;
    }

    if (m_count >= m_tableSize)
    {
        SetTableSize(m_tableSize * 2 + 1);
    }

    pNode->value = value;
    pNode->key = key;
    m_count++;
    EStringTableNoCaseNode*& pHead = m_table[hash % m_tableSize];
    pNode->pNext = pHead;
    pHead = pNode;
    return (STNCIteratorPtrType*)pNode;
}

STNCIteratorPtrType* EStringTableNoCase::Find(unsigned int hash, const char* key) const
{
    EStringTableNoCaseNode* pNode = m_table ? m_table[hash % m_tableSize] : NULL;
    while (pNode && stricmp(pNode->key, key) != 0)
    {
        pNode = pNode->pNext;
    }
    return (STNCIteratorPtrType*)pNode;
}

STNCIteratorPtrType* EStringTableNoCase::SetValue(const char* key, unsigned int value)
{
    unsigned int hash = Hash(key);
    STNCIteratorPtrType* i = Find(hash, key);
    if (!i)
    {
        i = InsertNew(hash, key, value);
    }
    else
    {
        ((EStringTableNoCaseNode*)i)->value = value;
    }
    return i;
}

void EStringTableNoCase::AutoSizeTable()
{
    int count = m_count;
    int tableSize = 1;
    while (tableSize < count)
    {
        tableSize *= 2;
    }
    if (tableSize > 1)
    {
        tableSize--;
    }
    SetTableSize(tableSize);
}

void EStringTableNoCase::RemoveAll()
{
    for (unsigned int index = 0; index < m_tableSize; index++)
    {
        EStringTableNoCaseNode* pNode = m_table[index];
        while (pNode)
        {
            EStringTableNoCaseNode* pNext = pNode->pNext;
            delete pNode;
            pNode = pNext;
        }
        m_table[index] = NULL;
    }
    m_count = 0;
}

void EStringTableNoCase::InitTable(int tableSize)
{
    m_table = (EStringTableNoCaseNode**)MainHeap()->MallocWrapper(tableSize * sizeof(*m_table), 0);
    m_tableSize = tableSize;
    memset(m_table, 0, m_tableSize * sizeof(*m_table));
}

bool EStringTableNoCase::Remove(const char* key)
{
    STNCIteratorPtrType* i = Find(key, NULL);
    if (!i)
    {
        return false;
    }

    Remove(i);
    return true;
}

bool EStringTableNoCase::operator==(const EStringTableNoCase& s) const
{
    if (m_count != s.m_count)
    {
        return false;
    }

    for (STNCIteratorPtrType* i = Head(); i; i = Next(i))
    {
        STNCIteratorPtrType* other = s.Find(GetKey(i), NULL);
        if (!other || GetValue(other) != GetValue(i))
        {
            return false;
        }
    }
    return true;
}

STNCIteratorPtrType* EStringTableNoCase::Find(const char* key, unsigned int* pValue) const
{
    STNCIteratorPtrType* i = Find(Hash(key), key);
    if (i && pValue)
    {
        *pValue = GetValue(i);
    }
    return i;
}

void EStringTableNoCase::Remove(STNCIteratorPtrType* i)
{
    EStringTableNoCaseNode* pNode = (EStringTableNoCaseNode*)i;
    unsigned int index = Hash(pNode->key) % m_tableSize;
    EStringTableNoCaseNode* pLast = NULL;
    for (EStringTableNoCaseNode* p = m_table[index]; p != pNode; p = p->pNext)
    {
        pLast = p;
    }

    if (pLast)
    {
        pLast->pNext = pNode->pNext;
    }
    else
    {
        m_table[index] = pNode->pNext;
    }
    delete pNode;
    m_count--;
}

unsigned int& EStringTableNoCase::operator[](const char* key)
{
    STNCIteratorPtrType* i = Find(key, NULL);
    if (!i)
    {
        i = InsertNew(Hash(key), key, 0);
    }
    return ((EStringTableNoCaseNode*)i)->value;
}

STNCIteratorPtrType* EStringTableNoCase::Head() const
{
    if (m_count == 0)
    {
        return NULL;
    }

    EStringTableNoCaseNode** ppNode = m_table;
    while (!*ppNode)
    {
        ppNode++;
    }
    return (STNCIteratorPtrType*)*ppNode;
}

EStringTableNoCase& EStringTableNoCase::operator+=(const EStringTableNoCase& s)
{
    for (unsigned int index = 0; index < s.m_tableSize; index++)
    {
        for (EStringTableNoCaseNode* pNode = s.m_table[index]; pNode; pNode = pNode->pNext)
        {
            Insert(pNode->key, pNode->value, true);
        }
    }
    return *this;
}
