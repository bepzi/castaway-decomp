#include "common/base/core/e_hashtable.h"
#include "common/base/core/e_debug.h"

EHashTable::EHashTable(int tableSize) { InitTable(tableSize); }

EHashTable::EHashTable(const EHashTable& s)
{
    InitTable(s.m_tableSize);
    *this += s;
}

EHashTable& EHashTable::operator=(const EHashTable& s)
{
    RemoveAll();
    *this += s;
    return *this;
}

EHashTable::~EHashTable()
{
    RemoveAll();
    MainHeap()->Free(m_table);
    m_table = NULL;
}

void EHashTable::InitTable(int tableSize)
{
    m_table = (EHashTableNode**)MainHeap()->MallocWrapper(tableSize * sizeof(*m_table), 0);
    m_tableSize = tableSize;
    ClearTable();
}

void EHashTable::ClearTable() { memset(m_table, 0, m_tableSize * sizeof(*m_table)); }

unsigned int& EHashTable::operator[](unsigned int key)
{
    unsigned int hash = Hash(key);
    HTIteratorPtrType* i = Find(hash, key);
    if (!i)
    {
        i = InsertNew(hash, key, 0);
    }
    return ((EHashTableNode*)i)->value;
}

HTIteratorPtrType* EHashTable::Insert(unsigned int key, unsigned int value, bool bAllowDuplicates)
{
    unsigned int hash = Hash(key);
    HTIteratorPtrType* i;
    if (bAllowDuplicates)
    {
        i = InsertNew(hash, key, value);
    }
    else if (Find(hash, key))
    {
        i = NULL;
    }
    else
    {
        i = InsertNew(hash, key, value);
    }
    return i;
}

HTIteratorPtrType* EHashTable::InsertNew(unsigned int hash, unsigned int key, unsigned int value)
{
    EHashTableNode* pNode = (EHashTableNode*)MainHeap()->MallocWrapper(sizeof(*pNode), 0);
    if (!pNode)
    {
        return NULL;
    }

    pNode->key = key;
    pNode->value = value;
    EHashTableNode*& pHead = m_table[hash];
    pNode->pEntryNext = pHead;
    pHead = pNode;
    m_list.AddTail(pNode);
    return (HTIteratorPtrType*)pNode;
}

void EHashTable::Remove(HTIteratorPtrType* i) { Remove(Hash(((EHashTableNode*)i)->key), i); }

void EHashTable::Remove(unsigned int index, HTIteratorPtrType* i)
{
    EHashTableNode** ppNode = &m_table[index];
    EHashTableNode* pNode = *ppNode;
    while (pNode)
    {
        if (pNode == (EHashTableNode*)i)
        {
            break;
        }
        ppNode = &pNode->pEntryNext;
        pNode = pNode->pEntryNext;
    }

    *ppNode = pNode->pEntryNext;
    m_list.Remove(pNode);
    MainHeap()->Free(pNode);
}

HTIteratorPtrType* EHashTable::Find(unsigned int key, unsigned int* pValue) const
{
    EHashTableNode* pNode = m_table[Hash(key)];
    while (pNode)
    {
        if (pNode->key == key)
        {
            if (pValue)
            {
                *pValue = pNode->value;
            }
            return (HTIteratorPtrType*)pNode;
        }
        pNode = pNode->pEntryNext;
    }
    return NULL;
}

HTIteratorPtrType* EHashTable::FindNext(HTIteratorPtrType* i, unsigned int* pValue) const
{
    EHashTableNode* pNode = (EHashTableNode*)i;
    unsigned int key = pNode->key;
    pNode = pNode->pEntryNext;
    while (pNode)
    {
        if (pNode->key == key)
        {
            if (pValue)
            {
                *pValue = pNode->value;
            }
            return (HTIteratorPtrType*)pNode;
        }
        pNode = pNode->pEntryNext;
    }
    return NULL;
}

HTIteratorPtrType* EHashTable::Find(unsigned int index, unsigned int key) const
{
    EHashTableNode* pNode = m_table[index];
    while (pNode)
    {
        if (pNode->key == key)
        {
            return (HTIteratorPtrType*)pNode;
        }
        pNode = pNode->pEntryNext;
    }
    return NULL;
}

void EHashTable::RemoveAll()
{
    m_list.DeleteAll();
    ClearTable();
}

void EHashTable::MoveContents(EHashTable& source)
{
    if (this == &source)
    {
        return;
    }

    RemoveAll();
    if (m_tableSize != source.m_tableSize)
    {
        MainHeap()->Free(m_table);
        m_table = NULL;
        InitTable(source.m_tableSize);
    }

    m_list.Set(source.m_list.Head(), source.m_list.Tail());
    memcpy(m_table, source.m_table, m_tableSize * sizeof(*m_table));
    source.m_list.Set(NULL, NULL);
    source.ClearTable();
}

int EHashTable::GetSize() const { return m_list.GetSize(); }

void EHashTable::AutoSizeTable()
{
    int count = GetSize();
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

void EHashTable::SetTableSize(int tableSize)
{
    if (m_tableSize == tableSize)
    {
        return;
    }

    E_ASSERT(tableSize * sizeof(*m_table) > 0);
    MainHeap()->Free(m_table);
    m_table = NULL;
    InitTable(tableSize);

    EHashTableNode* pNode = m_list.Head();
    while (pNode)
    {
        EHashTableNode*& pHead = m_table[Hash(pNode->key)];
        pNode->pEntryNext = pHead;
        pHead = pNode;
        pNode = pNode->pListNext;
    }
}

EHashTable& EHashTable::operator+=(const EHashTable& s)
{
    for (HTIteratorPtrType* i = s.Head(); i; i = Next(i))
    {
        unsigned int key = GetKey(i);
        InsertNew(Hash(key), key, GetValue(i));
    }
    return *this;
}
