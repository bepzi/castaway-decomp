#include "common/base/core/e_stringredblacktree.h"

EStringRedBlackTreeSentinel EStringRedBlackTree::m_sentinel = {
    (EStringRedBlackTreeNode*)&EStringRedBlackTree::m_sentinel,
    (EStringRedBlackTreeNode*)&EStringRedBlackTree::m_sentinel,
    0,
    0,
    0,
    SRB_BLACK,
    0,
    { 0, 0, 0, 0 },
};

EStringRedBlackTree::EStringRedBlackTree() : m_pRoot((EStringRedBlackTreeNode*)&m_sentinel) {}

void EStringRedBlackTree::SetValues(const EStringRedBlackTree& s, bool bAllowDuplicates)
{
    for (SRBIteratorPtrType* i = (SRBIteratorPtrType*)s.m_list.Head(); i; i = Next(i))
    {
        Insert(GetKey(i), ((EStringRedBlackTreeNode*)i)->value, bAllowDuplicates);
    }
}

void EStringRedBlackTree::RotateLeft(EStringRedBlackTreeNode* x)
{
    EStringRedBlackTreeNode* y = x->pRight;
    x->pRight = y->pLeft;
    if (y->pLeft != (EStringRedBlackTreeNode*)&m_sentinel)
    {
        y->pLeft->pParent = x;
    }

    if (y != (EStringRedBlackTreeNode*)&m_sentinel)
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
    if (x != (EStringRedBlackTreeNode*)&m_sentinel)
    {
        x->pParent = y;
    }
}

void EStringRedBlackTree::RotateRight(EStringRedBlackTreeNode* x)
{
    EStringRedBlackTreeNode* y = x->pLeft;
    x->pLeft = y->pRight;
    if (y->pRight != (EStringRedBlackTreeNode*)&m_sentinel)
    {
        y->pRight->pParent = x;
    }

    if (y != (EStringRedBlackTreeNode*)&m_sentinel)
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
    if (x != (EStringRedBlackTreeNode*)&m_sentinel)
    {
        x->pParent = y;
    }
}

void EStringRedBlackTree::InsertFixup(EStringRedBlackTreeNode* x)
{
    while (x != m_pRoot && x->pParent->color == SRB_RED)
    {
        if (x->pParent == x->pParent->pParent->pLeft)
        {
            EStringRedBlackTreeNode* y = x->pParent->pParent->pRight;
            if (y->color == SRB_RED)
            {
                x->pParent->color = SRB_BLACK;
                y->color = SRB_BLACK;
                x->pParent->pParent->color = SRB_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pRight)
            {
                x = x->pParent;
                RotateLeft(x);
            }
            x->pParent->color = SRB_BLACK;
            x->pParent->pParent->color = SRB_RED;
            RotateRight(x->pParent->pParent);
        }
        else
        {
            EStringRedBlackTreeNode* y = x->pParent->pParent->pLeft;
            if (y->color == SRB_RED)
            {
                x->pParent->color = SRB_BLACK;
                y->color = SRB_BLACK;
                x->pParent->pParent->color = SRB_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pLeft)
            {
                x = x->pParent;
                RotateRight(x);
            }
            x->pParent->color = SRB_BLACK;
            x->pParent->pParent->color = SRB_RED;
            RotateLeft(x->pParent->pParent);
        }
    }

    m_pRoot->color = SRB_BLACK;
}

inline EStringRedBlackTreeNode* FindKeyOrParent(EStringRedBlackTreeNode* pCurrent, const char* key)
{
    EStringRedBlackTreeNode* pParent = NULL;
    while (pCurrent != (EStringRedBlackTreeNode*)&EStringRedBlackTree::m_sentinel)
    {
        if (key == pCurrent->key)
        {
            return pCurrent;
        }

        pParent = pCurrent;
        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return pParent;
}

inline EStringRedBlackTreeNode* FindParent(EStringRedBlackTreeNode* pCurrent, const char* key)
{
    EStringRedBlackTreeNode* pParent = NULL;
    while (pCurrent != (EStringRedBlackTreeNode*)&EStringRedBlackTree::m_sentinel)
    {
        pParent = pCurrent;
        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return pParent;
}

unsigned int& EStringRedBlackTree::operator[](const char* key)
{
    EStringRedBlackTreeNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && key == p->key)
    {
        return p->value;
    }
    SRBIteratorPtrType* i = InsertAt(p, key, 0);
    return ((EStringRedBlackTreeNode*)i)->value;
}

SRBIteratorPtrType* EStringRedBlackTree::SetValue(const char* key, unsigned int value)
{
    EStringRedBlackTreeNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && key == p->key)
    {
        p->value = value;
        return (SRBIteratorPtrType*)p;
    }
    return InsertAt(p, key, value);
}

SRBIteratorPtrType* EStringRedBlackTree::Insert(const char* key, unsigned int value, bool bAllowDuplicates)
{
    if (bAllowDuplicates)
    {
        return InsertAt(FindParent(m_pRoot, key), key, value);
    }

    EStringRedBlackTreeNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && key == p->key)
    {
        return NULL;
    }
    return InsertAt(p, key, value);
}

SRBIteratorPtrType* EStringRedBlackTree::InsertAt(EStringRedBlackTreeNode* pParent, const char* key, unsigned int value)
{
    EStringRedBlackTreeNode* x = new EStringRedBlackTreeNode;
    if (!x)
    {
        return NULL;
    }

    x->pParent = pParent;
    x->pLeft = (EStringRedBlackTreeNode*)&m_sentinel;
    x->pRight = (EStringRedBlackTreeNode*)&m_sentinel;
    x->color = SRB_RED;
    x->key = key;
    x->value = value;

    if (pParent)
    {
        if (key < pParent->key)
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
    return (SRBIteratorPtrType*)x;
}

void EStringRedBlackTree::RemoveFixup(EStringRedBlackTreeNode* x)
{
    while (x != m_pRoot && x->color == SRB_BLACK)
    {
        if (x == x->pParent->pLeft)
        {
            EStringRedBlackTreeNode* w = x->pParent->pRight;
            if (w->color == SRB_RED)
            {
                w->color = SRB_BLACK;
                x->pParent->color = SRB_RED;
                RotateLeft(x->pParent);
                w = x->pParent->pRight;
            }

            if (w->pLeft->color == SRB_BLACK && w->pRight->color == SRB_BLACK)
            {
                w->color = SRB_RED;
                x = x->pParent;
                continue;
            }

            if (w->pRight->color == SRB_BLACK)
            {
                w->pLeft->color = SRB_BLACK;
                w->color = SRB_RED;
                RotateRight(w);
                w = x->pParent->pRight;
            }
            w->color = x->pParent->color;
            x->pParent->color = SRB_BLACK;
            w->pRight->color = SRB_BLACK;
            RotateLeft(x->pParent);
            x = m_pRoot;
        }
        else
        {
            EStringRedBlackTreeNode* w = x->pParent->pLeft;
            if (w->color == SRB_RED)
            {
                w->color = SRB_BLACK;
                x->pParent->color = SRB_RED;
                RotateRight(x->pParent);
                w = x->pParent->pLeft;
            }

            if (w->pRight->color == SRB_BLACK && w->pLeft->color == SRB_BLACK)
            {
                w->color = SRB_RED;
                x = x->pParent;
                continue;
            }

            if (w->pLeft->color == SRB_BLACK)
            {
                w->pRight->color = SRB_BLACK;
                w->color = SRB_RED;
                RotateLeft(w);
                w = x->pParent->pLeft;
            }
            w->color = x->pParent->color;
            x->pParent->color = SRB_BLACK;
            w->pLeft->color = SRB_BLACK;
            RotateRight(x->pParent);
            x = m_pRoot;
        }
    }

    x->color = SRB_BLACK;
}

bool EStringRedBlackTree::Remove(const char* key)
{
    SRBIteratorPtrType* i = Find(key, NULL);
    if (i)
    {
        Remove(i);
        return true;
    }
    return false;
}

void EStringRedBlackTree::Remove(SRBIteratorPtrType* i)
{
    EStringRedBlackTreeNode* y;
    EStringRedBlackTreeNode* x;
    EStringRedBlackTreeNode* z = (EStringRedBlackTreeNode*)i;
    m_list.Remove(z);

    if (z->pLeft == (EStringRedBlackTreeNode*)&m_sentinel || z->pRight == (EStringRedBlackTreeNode*)&m_sentinel)
    {
        y = z;
    }
    else
    {
        y = z->pRight;
        while (y->pLeft != (EStringRedBlackTreeNode*)&m_sentinel)
        {
            y = y->pLeft;
        }
    }

    if (y->pLeft != (EStringRedBlackTreeNode*)&m_sentinel)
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

    if (y->color == SRB_BLACK)
    {
        RemoveFixup(x);
    }

    if (swapY)
    {
        y->color = z->color;
        y->pLeft = z->pLeft;
        if (y->pLeft != (EStringRedBlackTreeNode*)&m_sentinel)
        {
            y->pLeft->pParent = y;
        }
        y->pRight = z->pRight;
        if (y->pRight != (EStringRedBlackTreeNode*)&m_sentinel)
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

SRBIteratorPtrType* EStringRedBlackTree::Find(const char* key, unsigned int* pValue) const
{
    EStringRedBlackTreeNode* pCurrent = m_pRoot;
    while (pCurrent != (EStringRedBlackTreeNode*)&m_sentinel)
    {
        if (key == pCurrent->key)
        {
            if (pValue)
            {
                *pValue = pCurrent->value;
            }
            return (SRBIteratorPtrType*)pCurrent;
        }

        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return NULL;
}

void EStringRedBlackTree::RemoveAll()
{
    m_list.DeleteAll();
    m_pRoot = (EStringRedBlackTreeNode*)&m_sentinel;
}

EStringRedBlackTree& EStringRedBlackTree::operator=(const EStringRedBlackTree& s)
{
    if (this != &s)
    {
        RemoveAll();
        SetValues(s, true);
    }
    return *this;
}
