#include "common/base/core/e_stringredblacktreenocase.h"
#include <string.h>

EStringRedBlackTreeNoCaseNoCaseSentinel EStringRedBlackTreeNoCase::m_sentinel = {
    (EStringRedBlackTreeNoCaseNoCaseNode*)&EStringRedBlackTreeNoCase::m_sentinel,
    (EStringRedBlackTreeNoCaseNoCaseNode*)&EStringRedBlackTreeNoCase::m_sentinel,
    0,
    0,
    0,
    SRBNC_BLACK,
    0,
    { 0, 0, 0, 0 },
};

EStringRedBlackTreeNoCase::EStringRedBlackTreeNoCase() : m_pRoot((EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel) {}

inline EStringRedBlackTreeNoCaseNoCaseNode* FindKeyOrParent(EStringRedBlackTreeNoCaseNoCaseNode* pCurrent,
                                                            const char* key)
{
    EStringRedBlackTreeNoCaseNoCaseNode* pParent = NULL;
    while (pCurrent != (EStringRedBlackTreeNoCaseNoCaseNode*)&EStringRedBlackTreeNoCase::m_sentinel)
    {
        int diff = stricmp(key, pCurrent->key);
        if (diff == 0)
        {
            return pCurrent;
        }

        pParent = pCurrent;
        pCurrent = diff < 0 ? pCurrent->pLeft : pCurrent->pRight;
    }

    return pParent;
}

inline EStringRedBlackTreeNoCaseNoCaseNode* FindParent(EStringRedBlackTreeNoCaseNoCaseNode* pCurrent, const char* key)
{
    EStringRedBlackTreeNoCaseNoCaseNode* pParent = NULL;
    while (pCurrent != (EStringRedBlackTreeNoCaseNoCaseNode*)&EStringRedBlackTreeNoCase::m_sentinel)
    {
        pParent = pCurrent;
        pCurrent = stricmp(key, pCurrent->key) < 0 ? pCurrent->pLeft : pCurrent->pRight;
    }

    return pParent;
}

unsigned int& EStringRedBlackTreeNoCase::operator[](const char* key)
{
    EStringRedBlackTreeNoCaseNoCaseNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && stricmp(key, p->key) == 0)
    {
        return p->value;
    }
    SRBNCIteratorPtrType* i = InsertAt(p, key, 0);
    return ((EStringRedBlackTreeNoCaseNoCaseNode*)i)->value;
}

SRBNCIteratorPtrType* EStringRedBlackTreeNoCase::SetValue(const char* key, unsigned int value)
{
    EStringRedBlackTreeNoCaseNoCaseNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && stricmp(key, p->key) == 0)
    {
        p->value = value;
        return (SRBNCIteratorPtrType*)p;
    }
    return InsertAt(p, key, value);
}

SRBNCIteratorPtrType* EStringRedBlackTreeNoCase::Insert(const char* key, unsigned int value, bool bAllowDuplicates)
{
    if (bAllowDuplicates)
    {
        return InsertAt(FindParent(m_pRoot, key), key, value);
    }

    EStringRedBlackTreeNoCaseNoCaseNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && stricmp(key, p->key) == 0)
    {
        return NULL;
    }
    return InsertAt(p, key, value);
}

SRBNCIteratorPtrType* EStringRedBlackTreeNoCase::InsertAt(EStringRedBlackTreeNoCaseNoCaseNode* pParent,
                                                          const char* key,
                                                          unsigned int value)
{
    EStringRedBlackTreeNoCaseNoCaseNode* x = new EStringRedBlackTreeNoCaseNoCaseNode;
    if (!x)
    {
        return NULL;
    }

    x->pParent = pParent;
    x->pLeft = (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel;
    x->pRight = (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel;
    x->color = SRBNC_RED;
    x->key = key;
    x->value = value;

    if (pParent)
    {
        if (stricmp(key, pParent->key) < 0)
        {
            pParent->pLeft = x;
            m_list.InsertBefore(pParent, x);
        }
        else
        {
            pParent->pRight = x;
            m_list.InsertAfter(pParent, x);
        }
    }
    else
    {
        m_pRoot = x;
        m_list.AddHead(x);
    }

    InsertFixup(x);
    return (SRBNCIteratorPtrType*)x;
}

void EStringRedBlackTreeNoCase::RotateLeft(EStringRedBlackTreeNoCaseNoCaseNode* x)
{
    EStringRedBlackTreeNoCaseNoCaseNode* y = x->pRight;
    x->pRight = y->pLeft;
    if (y->pLeft != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        y->pLeft->pParent = x;
    }

    if (y != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        y->pParent = x->pParent;
    }
    if (x->pParent)
    {
        if (x == x->pParent->pLeft)
        {
            x->pParent->pLeft = y;
        }
        else
        {
            x->pParent->pRight = y;
        }
    }
    else
    {
        m_pRoot = y;
    }

    y->pLeft = x;
    if (x != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        x->pParent = y;
    }
}

void EStringRedBlackTreeNoCase::RotateRight(EStringRedBlackTreeNoCaseNoCaseNode* x)
{
    EStringRedBlackTreeNoCaseNoCaseNode* y = x->pLeft;
    x->pLeft = y->pRight;
    if (y->pRight != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        y->pRight->pParent = x;
    }

    if (y != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        y->pParent = x->pParent;
    }
    if (x->pParent)
    {
        if (x == x->pParent->pRight)
        {
            x->pParent->pRight = y;
        }
        else
        {
            x->pParent->pLeft = y;
        }
    }
    else
    {
        m_pRoot = y;
    }

    y->pRight = x;
    if (x != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        x->pParent = y;
    }
}

void EStringRedBlackTreeNoCase::InsertFixup(EStringRedBlackTreeNoCaseNoCaseNode* x)
{
    while (x != m_pRoot && x->pParent->color == SRBNC_RED)
    {
        if (x->pParent == x->pParent->pParent->pLeft)
        {
            EStringRedBlackTreeNoCaseNoCaseNode* y = x->pParent->pParent->pRight;
            if (y->color == SRBNC_RED)
            {
                x->pParent->color = SRBNC_BLACK;
                y->color = SRBNC_BLACK;
                x->pParent->pParent->color = SRBNC_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pRight)
            {
                x = x->pParent;
                RotateLeft(x);
            }
            x->pParent->color = SRBNC_BLACK;
            x->pParent->pParent->color = SRBNC_RED;
            RotateRight(x->pParent->pParent);
        }
        else
        {
            EStringRedBlackTreeNoCaseNoCaseNode* y = x->pParent->pParent->pLeft;
            if (y->color == SRBNC_RED)
            {
                x->pParent->color = SRBNC_BLACK;
                y->color = SRBNC_BLACK;
                x->pParent->pParent->color = SRBNC_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pLeft)
            {
                x = x->pParent;
                RotateRight(x);
            }
            x->pParent->color = SRBNC_BLACK;
            x->pParent->pParent->color = SRBNC_RED;
            RotateLeft(x->pParent->pParent);
        }
    }

    m_pRoot->color = SRBNC_BLACK;
}

void EStringRedBlackTreeNoCase::RemoveFixup(EStringRedBlackTreeNoCaseNoCaseNode* x)
{
    while (x != m_pRoot && x->color == SRBNC_BLACK)
    {
        if (x == x->pParent->pLeft)
        {
            EStringRedBlackTreeNoCaseNoCaseNode* w = x->pParent->pRight;
            if (w->color == SRBNC_RED)
            {
                w->color = SRBNC_BLACK;
                x->pParent->color = SRBNC_RED;
                RotateLeft(x->pParent);
                w = x->pParent->pRight;
            }

            if (w->pLeft->color == SRBNC_BLACK && w->pRight->color == SRBNC_BLACK)
            {
                w->color = SRBNC_RED;
                x = x->pParent;
                continue;
            }

            if (w->pRight->color == SRBNC_BLACK)
            {
                w->pLeft->color = SRBNC_BLACK;
                w->color = SRBNC_RED;
                RotateRight(w);
                w = x->pParent->pRight;
            }
            w->color = x->pParent->color;
            x->pParent->color = SRBNC_BLACK;
            w->pRight->color = SRBNC_BLACK;
            RotateLeft(x->pParent);
            x = m_pRoot;
        }
        else
        {
            EStringRedBlackTreeNoCaseNoCaseNode* w = x->pParent->pLeft;
            if (w->color == SRBNC_RED)
            {
                w->color = SRBNC_BLACK;
                x->pParent->color = SRBNC_RED;
                RotateRight(x->pParent);
                w = x->pParent->pLeft;
            }

            if (w->pRight->color == SRBNC_BLACK && w->pLeft->color == SRBNC_BLACK)
            {
                w->color = SRBNC_RED;
                x = x->pParent;
                continue;
            }

            if (w->pLeft->color == SRBNC_BLACK)
            {
                w->pRight->color = SRBNC_BLACK;
                w->color = SRBNC_RED;
                RotateLeft(w);
                w = x->pParent->pLeft;
            }
            w->color = x->pParent->color;
            x->pParent->color = SRBNC_BLACK;
            w->pLeft->color = SRBNC_BLACK;
            RotateRight(x->pParent);
            x = m_pRoot;
        }
    }

    x->color = SRBNC_BLACK;
}

bool EStringRedBlackTreeNoCase::Remove(const char* key)
{
    SRBNCIteratorPtrType* i = Find(key, NULL);
    if (i)
    {
        Remove(i);
        return true;
    }
    return false;
}

void EStringRedBlackTreeNoCase::Remove(SRBNCIteratorPtrType* i)
{
    EStringRedBlackTreeNoCaseNoCaseNode* y;
    EStringRedBlackTreeNoCaseNoCaseNode* x;
    EStringRedBlackTreeNoCaseNoCaseNode* z = (EStringRedBlackTreeNoCaseNoCaseNode*)i;
    m_list.Remove(z);

    if (z->pLeft == (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel ||
        z->pRight == (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        y = z;
    }
    else
    {
        y = z->pRight;
        while (y->pLeft != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
        {
            y = y->pLeft;
        }
    }

    if (y->pLeft != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        x = y->pLeft;
    }
    else
    {
        x = y->pRight;
    }

    x->pParent = y->pParent;
    if (y->pParent)
    {
        if (y == y->pParent->pLeft)
        {
            y->pParent->pLeft = x;
        }
        else
        {
            y->pParent->pRight = x;
        }
    }
    else
    {
        m_pRoot = x;
    }

    bool swapY = y != z;
    if (swapY)
    {
        z->key = y->key;
        z->value = y->value;
    }

    if (y->color == SRBNC_BLACK)
    {
        RemoveFixup(x);
    }

    if (swapY)
    {
        y->color = z->color;
        y->pLeft = z->pLeft;
        if (y->pLeft != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
        {
            y->pLeft->pParent = y;
        }
        y->pRight = z->pRight;
        if (y->pRight != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
        {
            y->pRight->pParent = y;
        }

        y->pParent = z->pParent;
        if (y->pParent)
        {
            if (y->pParent->pRight == z)
            {
                y->pParent->pRight = y;
            }
            else if (y->pParent->pLeft == z)
            {
                y->pParent->pLeft = y;
            }
        }
        if (m_pRoot == z)
        {
            m_pRoot = y;
        }
    }

    delete z;
}

unsigned int EStringRedBlackTreeNoCase::GetValue(const char* key, unsigned int defaultValue) const
{
    unsigned int value;
    return Find(key, &value) ? value : defaultValue;
}

SRBNCIteratorPtrType* EStringRedBlackTreeNoCase::Find(const char* key, unsigned int* pValue) const
{
    EStringRedBlackTreeNoCaseNoCaseNode* pCurrent = m_pRoot;
    while (pCurrent != (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel)
    {
        int diff = stricmp(key, pCurrent->key);
        if (diff == 0)
        {
            if (pValue)
            {
                *pValue = pCurrent->value;
            }
            return (SRBNCIteratorPtrType*)pCurrent;
        }

        pCurrent = diff < 0 ? pCurrent->pLeft : pCurrent->pRight;
    }

    return NULL;
}

void EStringRedBlackTreeNoCase::RemoveAll()
{
    m_list.DeleteAll();
    m_pRoot = (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel;
}

bool EStringRedBlackTreeNoCase::operator==(const EStringRedBlackTreeNoCase& s) const
{
    EStringRedBlackTreeNoCaseNoCaseNode* a = Head();
    EStringRedBlackTreeNoCaseNoCaseNode* b = s.Head();
    while (a && b)
    {
        if (stricmp(a->key, b->key) != 0 || a->value != b->value)
        {
            return false;
        }
        a = a->pNext;
        b = b->pNext;
    }
    return !a && !b;
}

void EStringRedBlackTreeNoCase::MoveContents(EStringRedBlackTreeNoCase& source)
{
    RemoveAll();
    m_list.Set(source.m_list.Head(), source.m_list.Tail());
    m_pRoot = source.m_pRoot;
    source.m_list.Set(NULL, NULL);
    source.m_pRoot = (EStringRedBlackTreeNoCaseNoCaseNode*)&m_sentinel;
}
