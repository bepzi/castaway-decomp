#include "common/base/core/e_stringtable.h"
#include <string.h>

EStringTable::EStringTable() : m_table(NULL), m_tableSize(0), m_count(0) {}

EStringTable::EStringTable(const EStringTable& s) : m_table(NULL), m_tableSize(0), m_count(0)
{
    SetTableSize(s.m_tableSize);
    *this += s;
}

EStringTable& EStringTable::operator=(const EStringTable& s)
{
    RemoveAll();
    *this += s;
    return *this;
}

EStringTable::~EStringTable()
{
    RemoveAll();
    MainHeap()->Free(m_table);
}

unsigned int EStringTable::GetValue(const char* key, unsigned int defaultValue) const
{
    unsigned int value;
    if (Find(key, &value))
    {
        return value;
    }
    return defaultValue;
}

void EStringTable::SetValues(const EStringTable& s)
{
    for (STIteratorPtrType* i = s.Head(); i; i = s.Next(i))
    {
        SetValue(GetKey(i), GetValue(i));
    }
}

STIteratorPtrType* EStringTable::Insert(const char* key, unsigned int value, bool bAllowDuplicates)
{
    unsigned int hash = Hash(key);
    STIteratorPtrType* i = NULL;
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

STIteratorPtrType* EStringTable::Next(STIteratorPtrType* i) const
{
    EStringTableNode* pNode = (EStringTableNode*)i;
    if (pNode->pNext)
    {
        return (STIteratorPtrType*)pNode->pNext;
    }

    for (unsigned int index = Hash(pNode->key) % m_tableSize + 1; index < m_tableSize; index++)
    {
        if (m_table[index])
        {
            return (STIteratorPtrType*)m_table[index];
        }
    }
    return NULL;
}

void EStringTable::RemoveValue(unsigned int value)
{
    STIteratorPtrType* i = Head();
    while (i)
    {
        STIteratorPtrType* next = Next(i);
        if (GetValue(i) == value)
        {
            Remove(i);
        }
        i = next;
    }
}

void EStringTable::SetTableSize(int tableSize)
{
    if (tableSize == m_tableSize)
    {
        return;
    }

    EStringTableNode** oldTable = m_table;
    unsigned int oldTableSize = m_tableSize;
    InitTable(tableSize);

    while (oldTableSize--)
    {
        EStringTableNode* pNode = oldTable[oldTableSize];
        while (pNode)
        {
            EStringTableNode* pNext = pNode->pNext;
            EStringTableNode*& pHead = m_table[Hash(pNode->key) % tableSize];
            pNode->pNext = pHead;
            pHead = pNode;
            pNode = pNext;
        }
    }
    MainHeap()->Free(oldTable);
}

STIteratorPtrType* EStringTable::InsertNew(unsigned int hash, const char* key, unsigned int value)
{
    EStringTableNode* pNode = new EStringTableNode;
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
    EStringTableNode*& pHead = m_table[hash % m_tableSize];
    pNode->pNext = pHead;
    pHead = pNode;
    return (STIteratorPtrType*)pNode;
}

STIteratorPtrType* EStringTable::Find(unsigned int hash, const char* key) const
{
    EStringTableNode* pNode = m_table ? m_table[hash % m_tableSize] : NULL;
    while (pNode && strcmp(pNode->key, key) != 0)
    {
        pNode = pNode->pNext;
    }
    return (STIteratorPtrType*)pNode;
}

STIteratorPtrType* EStringTable::SetValue(const char* key, unsigned int value)
{
    unsigned int hash = Hash(key);
    STIteratorPtrType* i = Find(hash, key);
    if (!i)
    {
        i = InsertNew(hash, key, value);
    }
    else
    {
        ((EStringTableNode*)i)->value = value;
    }
    return i;
}

void EStringTable::AutoSizeTable()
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

void EStringTable::RemoveAll()
{
    for (unsigned int index = 0; index < m_tableSize; index++)
    {
        EStringTableNode* pNode = m_table[index];
        while (pNode)
        {
            EStringTableNode* pNext = pNode->pNext;
            delete pNode;
            pNode = pNext;
        }
        m_table[index] = NULL;
    }
    m_count = 0;
}

void EStringTable::InitTable(int tableSize)
{
    m_table = (EStringTableNode**)MainHeap()->MallocWrapper(tableSize * sizeof(*m_table), 0);
    m_tableSize = tableSize;
    memset(m_table, 0, m_tableSize * sizeof(*m_table));
}

bool EStringTable::Remove(const char* key)
{
    STIteratorPtrType* i = Find(key, NULL);
    if (!i)
    {
        return false;
    }

    Remove(i);
    return true;
}

bool EStringTable::operator==(const EStringTable& s) const
{
    if (m_count != s.m_count)
    {
        return false;
    }

    for (STIteratorPtrType* i = Head(); i; i = Next(i))
    {
        STIteratorPtrType* other = s.Find(GetKey(i), NULL);
        if (!other || GetValue(other) != GetValue(i))
        {
            return false;
        }
    }
    return true;
}

STIteratorPtrType* EStringTable::Find(const char* key, unsigned int* pValue) const
{
    STIteratorPtrType* i = Find(Hash(key), key);
    if (i && pValue)
    {
        *pValue = GetValue(i);
    }
    return i;
}

void EStringTable::Remove(STIteratorPtrType* i)
{
    EStringTableNode* pNode = (EStringTableNode*)i;
    unsigned int index = Hash(pNode->key) % m_tableSize;
    EStringTableNode* pLast = NULL;
    for (EStringTableNode* p = m_table[index]; p != pNode; p = p->pNext)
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

unsigned int& EStringTable::operator[](const char* key)
{
    STIteratorPtrType* i = Find(key, NULL);
    if (!i)
    {
        i = InsertNew(Hash(key), key, 0);
    }
    return ((EStringTableNode*)i)->value;
}

STIteratorPtrType* EStringTable::Head() const
{
    if (m_count == 0)
    {
        return NULL;
    }

    EStringTableNode** ppNode = m_table;
    while (!*ppNode)
    {
        ppNode++;
    }
    return (STIteratorPtrType*)*ppNode;
}

EStringTable& EStringTable::operator+=(const EStringTable& s)
{
    for (unsigned int index = 0; index < s.m_tableSize; index++)
    {
        for (EStringTableNode* pNode = s.m_table[index]; pNode; pNode = pNode->pNext)
        {
            Insert(pNode->key, pNode->value, true);
        }
    }
    return *this;
}
