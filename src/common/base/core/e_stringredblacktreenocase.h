#ifndef COMMON_BASE_CORE_E_STRINGREDBLACKTREENOCASE_H
#define COMMON_BASE_CORE_E_STRINGREDBLACKTREENOCASE_H

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"
#include "common/base/core/e_string.h"

class SRBNCIteratorPtrType;

enum SRBNCNodeColor
{
    SRBNC_BLACK = 0,
    SRBNC_RED = 1
};

struct EStringRedBlackTreeNoCaseNoCaseNode
{
    EStringRedBlackTreeNoCaseNoCaseNode* pLeft;
    EStringRedBlackTreeNoCaseNoCaseNode* pRight;
    EStringRedBlackTreeNoCaseNoCaseNode* pParent;
    EStringRedBlackTreeNoCaseNoCaseNode* pLast;
    EStringRedBlackTreeNoCaseNoCaseNode* pNext;
    SRBNCNodeColor color;
    unsigned int value;
    EString key;
};

struct EStringRedBlackTreeNoCaseNoCaseSentinel
{
    EStringRedBlackTreeNoCaseNoCaseNode* pLeft;
    EStringRedBlackTreeNoCaseNoCaseNode* pRight;
    EStringRedBlackTreeNoCaseNoCaseNode* pParent;
    EStringRedBlackTreeNoCaseNoCaseNode* pLast;
    EStringRedBlackTreeNoCaseNoCaseNode* pNext;
    SRBNCNodeColor color;
    unsigned int value;
    unsigned char key[4];
};

class EStringRedBlackTreeNoCase
{
public:
    EStringRedBlackTreeNoCase();
    ~EStringRedBlackTreeNoCase() { RemoveAll(); }
    void RotateLeft(EStringRedBlackTreeNoCaseNoCaseNode* x);
    void RotateRight(EStringRedBlackTreeNoCaseNoCaseNode* x);
    void InsertFixup(EStringRedBlackTreeNoCaseNoCaseNode* x);
    unsigned int& operator[](const char* key);
    SRBNCIteratorPtrType* SetValue(const char* key, unsigned int value);
    SRBNCIteratorPtrType* Insert(const char* key, unsigned int value, bool bAllowDuplicates);
    SRBNCIteratorPtrType* InsertAt(EStringRedBlackTreeNoCaseNoCaseNode* pParent, const char* key, unsigned int value);
    void RemoveFixup(EStringRedBlackTreeNoCaseNoCaseNode* x);
    bool Remove(const char* key);
    void Remove(SRBNCIteratorPtrType* i);
    unsigned int GetValue(const char* key, unsigned int defaultValue) const;
    SRBNCIteratorPtrType* Find(const char* key, unsigned int* pValue) const;
    void RemoveAll();
    bool operator==(const EStringRedBlackTreeNoCase& s) const;
    void MoveContents(EStringRedBlackTreeNoCase& source);
    EStringRedBlackTreeNoCaseNoCaseNode* Head() const { return m_list.Head(); }
    static SRBNCIteratorPtrType* Next(SRBNCIteratorPtrType* i)
    { return (SRBNCIteratorPtrType*)((EStringRedBlackTreeNoCaseNoCaseNode*)i)->pNext; }
    static const char* GetKey(SRBNCIteratorPtrType* i) { return ((EStringRedBlackTreeNoCaseNoCaseNode*)i)->key; }

    static EStringRedBlackTreeNoCaseNoCaseSentinel m_sentinel;

protected:
    TLinkedList<EStringRedBlackTreeNoCaseNoCaseNode,
                offsetof(EStringRedBlackTreeNoCaseNoCaseNode, pLast),
                offsetof(EStringRedBlackTreeNoCaseNoCaseNode, pNext)>
        m_list;
    EStringRedBlackTreeNoCaseNoCaseNode* m_pRoot;
};

#endif
