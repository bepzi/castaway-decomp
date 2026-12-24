#include "common/base/core/e_floattree.h"

EFloatTreeSentinel EFloatTree::m_sentinel = {
    (EFloatTreeNode*)&EFloatTree::m_sentinel,
    (EFloatTreeNode*)&EFloatTree::m_sentinel,
    0,
    0,
    0,
    FT_BLACK,
    0,
    { 0, 0, 0, 0 },
};

EFloatTree::EFloatTree() : m_pRoot((EFloatTreeNode*)&m_sentinel) {}

EFloatTree::EFloatTree(const EFloatTree& s) : m_pRoot((EFloatTreeNode*)&m_sentinel)
{
    for (FTIteratorPtrType* i = (FTIteratorPtrType*)s.m_list.Head(); i; i = Next(i))
    {
        Insert(GetKey(i), ((EFloatTreeNode*)i)->value, true);
    }
}

void EFloatTree::RotateLeft(EFloatTreeNode* x)
{
    EFloatTreeNode* y = x->pRight;
    x->pRight = y->pLeft;
    if (y->pLeft != (EFloatTreeNode*)&m_sentinel)
    {
        y->pLeft->pParent = x;
    }

    if (y != (EFloatTreeNode*)&m_sentinel)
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
    if (x != (EFloatTreeNode*)&m_sentinel)
    {
        x->pParent = y;
    }
}

void EFloatTree::RotateRight(EFloatTreeNode* x)
{
    EFloatTreeNode* y = x->pLeft;
    x->pLeft = y->pRight;
    if (y->pRight != (EFloatTreeNode*)&m_sentinel)
    {
        y->pRight->pParent = x;
    }

    if (y != (EFloatTreeNode*)&m_sentinel)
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
    if (x != (EFloatTreeNode*)&m_sentinel)
    {
        x->pParent = y;
    }
}

void EFloatTree::InsertFixup(EFloatTreeNode* x)
{
    while (x != m_pRoot && x->pParent->color == FT_RED)
    {
        if (x->pParent == x->pParent->pParent->pLeft)
        {
            EFloatTreeNode* y = x->pParent->pParent->pRight;
            if (y->color == FT_RED)
            {
                x->pParent->color = FT_BLACK;
                y->color = FT_BLACK;
                x->pParent->pParent->color = FT_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pRight)
            {
                x = x->pParent;
                RotateLeft(x);
            }
            x->pParent->color = FT_BLACK;
            x->pParent->pParent->color = FT_RED;
            RotateRight(x->pParent->pParent);
        }
        else
        {
            EFloatTreeNode* y = x->pParent->pParent->pLeft;
            if (y->color == FT_RED)
            {
                x->pParent->color = FT_BLACK;
                y->color = FT_BLACK;
                x->pParent->pParent->color = FT_RED;
                x = x->pParent->pParent;
                continue;
            }

            if (x == x->pParent->pLeft)
            {
                x = x->pParent;
                RotateRight(x);
            }
            x->pParent->color = FT_BLACK;
            x->pParent->pParent->color = FT_RED;
            RotateLeft(x->pParent->pParent);
        }
    }

    m_pRoot->color = FT_BLACK;
}

inline EFloatTreeNode* FindKeyOrParent(EFloatTreeNode* pCurrent, float key)
{
    EFloatTreeNode* pParent = NULL;
    while (pCurrent != (EFloatTreeNode*)&EFloatTree::m_sentinel)
    {
        if (key == pCurrent->key)
        {
            return pCurrent;
        }

        pParent = pCurrent;
        if (key < pCurrent->key)
        {
            pCurrent = pCurrent->pLeft;
        }
        else
        {
            pCurrent = pCurrent->pRight;
        }
    }

    return pParent;
}

inline EFloatTreeNode* FindParent(EFloatTreeNode* pCurrent, float key)
{
    EFloatTreeNode* pParent = NULL;
    while (pCurrent != (EFloatTreeNode*)&EFloatTree::m_sentinel)
    {
        pParent = pCurrent;
        if (key < pCurrent->key)
        {
            pCurrent = pCurrent->pLeft;
        }
        else
        {
            pCurrent = pCurrent->pRight;
        }
    }

    return pParent;
}

unsigned int& EFloatTree::operator[](float key)
{
    EFloatTreeNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && p->key == key)
    {
        return p->value;
    }
    FTIteratorPtrType* i = InsertAt(p, key, 0);
    return ((EFloatTreeNode*)i)->value;
}

FTIteratorPtrType* EFloatTree::SetValue(float key, unsigned int value)
{
    EFloatTreeNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && p->key == key)
    {
        p->value = value;
        return (FTIteratorPtrType*)p;
    }
    return InsertAt(p, key, value);
}

FTIteratorPtrType* EFloatTree::Insert(float key, unsigned int value, bool bAllowDuplicates)
{
    if (bAllowDuplicates)
    {
        return InsertAt(FindParent(m_pRoot, key), key, value);
    }

    EFloatTreeNode* p = FindKeyOrParent(m_pRoot, key);
    if (p && p->key == key)
    {
        return NULL;
    }
    return InsertAt(p, key, value);
}

FTIteratorPtrType* EFloatTree::InsertAt(EFloatTreeNode* pParent, float key, unsigned int value)
{
    EFloatTreeNode* x = new EFloatTreeNode;
    if (!x)
    {
        return NULL;
    }

    x->pParent = pParent;
    x->pLeft = (EFloatTreeNode*)&m_sentinel;
    x->pRight = (EFloatTreeNode*)&m_sentinel;
    x->color = FT_RED;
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
    return (FTIteratorPtrType*)x;
}

void EFloatTree::RemoveFixup(EFloatTreeNode* x)
{
    while (x != m_pRoot && x->color == FT_BLACK)
    {
        if (x == x->pParent->pLeft)
        {
            EFloatTreeNode* w = x->pParent->pRight;
            if (w->color == FT_RED)
            {
                w->color = FT_BLACK;
                x->pParent->color = FT_RED;
                RotateLeft(x->pParent);
                w = x->pParent->pRight;
            }

            if (w->pLeft->color == FT_BLACK && w->pRight->color == FT_BLACK)
            {
                w->color = FT_RED;
                x = x->pParent;
                continue;
            }

            if (w->pRight->color == FT_BLACK)
            {
                w->pLeft->color = FT_BLACK;
                w->color = FT_RED;
                RotateRight(w);
                w = x->pParent->pRight;
            }
            w->color = x->pParent->color;
            x->pParent->color = FT_BLACK;
            w->pRight->color = FT_BLACK;
            RotateLeft(x->pParent);
            x = m_pRoot;
        }
        else
        {
            EFloatTreeNode* w = x->pParent->pLeft;
            if (w->color == FT_RED)
            {
                w->color = FT_BLACK;
                x->pParent->color = FT_RED;
                RotateRight(x->pParent);
                w = x->pParent->pLeft;
            }

            if (w->pRight->color == FT_BLACK && w->pLeft->color == FT_BLACK)
            {
                w->color = FT_RED;
                x = x->pParent;
                continue;
            }

            if (w->pLeft->color == FT_BLACK)
            {
                w->pRight->color = FT_BLACK;
                w->color = FT_RED;
                RotateLeft(w);
                w = x->pParent->pLeft;
            }
            w->color = x->pParent->color;
            x->pParent->color = FT_BLACK;
            w->pLeft->color = FT_BLACK;
            RotateRight(x->pParent);
            x = m_pRoot;
        }
    }

    x->color = FT_BLACK;
}

bool EFloatTree::Remove(float key)
{
    FTIteratorPtrType* i = Find(key, NULL);
    if (i)
    {
        Remove(i);
        return true;
    }
    return false;
}

void EFloatTree::Remove(FTIteratorPtrType* i)
{
    EFloatTreeNode* y;
    EFloatTreeNode* x;
    EFloatTreeNode* z = (EFloatTreeNode*)i;
    m_list.Remove(z);

    if (z->pLeft == (EFloatTreeNode*)&m_sentinel || z->pRight == (EFloatTreeNode*)&m_sentinel)
    {
        y = z;
    }
    else
    {
        y = z->pRight;
        while (y->pLeft != (EFloatTreeNode*)&m_sentinel)
        {
            y = y->pLeft;
        }
    }

    if (y->pLeft != (EFloatTreeNode*)&m_sentinel)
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

    if (y->color == FT_BLACK)
    {
        RemoveFixup(x);
    }

    if (swapY)
    {
        y->color = z->color;
        y->pLeft = z->pLeft;
        if (y->pLeft != (EFloatTreeNode*)&m_sentinel)
        {
            y->pLeft->pParent = y;
        }
        y->pRight = z->pRight;
        if (y->pRight != (EFloatTreeNode*)&m_sentinel)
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

FTIteratorPtrType* EFloatTree::Find(float key, unsigned int* pValue) const
{
    EFloatTreeNode* pCurrent = m_pRoot;
    while (pCurrent != (EFloatTreeNode*)&m_sentinel)
    {
        if (key == pCurrent->key)
        {
            if (pValue)
            {
                *pValue = pCurrent->value;
            }
            return (FTIteratorPtrType*)pCurrent;
        }

        pCurrent = key < pCurrent->key ? pCurrent->pLeft : pCurrent->pRight;
    }

    return NULL;
}

void EFloatTree::RemoveAll()
{
    m_list.DeleteAll();
    m_pRoot = (EFloatTreeNode*)&m_sentinel;
}
