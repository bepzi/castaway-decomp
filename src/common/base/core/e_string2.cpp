#include "common/base/core/e_string2.h"
#include "common/base/core/e_string.h"

unsigned short _estring2Error[8] = { '<', 'e', 'r', 'r', 'o', 'r', '>' };

int EString2::StrLenC16(const unsigned short* pChar)
{
    if (!pChar)
        return 0;
    int count = 0;
    while (*pChar)
    {
        count++;
        pChar++;
    }
    return count;
}

enum SRBNodeColor
{
    SRB_BLACK = 0,
    SRB_RED = 1
};

struct EStringRedBlackTreeNode
{
    EStringRedBlackTreeNode* pLeft;
    EStringRedBlackTreeNode* pRight;
    EStringRedBlackTreeNode* pParent;
    EStringRedBlackTreeNode* pLast;
    EStringRedBlackTreeNode* pNext;
    SRBNodeColor color;
    unsigned int value;
    EString key;
};

struct EStringRedBlackTreeSentinel
{
    EStringRedBlackTreeNode* pLeft;
    EStringRedBlackTreeNode* pRight;
    EStringRedBlackTreeNode* pParent;
    EStringRedBlackTreeNode* pLast;
    EStringRedBlackTreeNode* pNext;
    SRBNodeColor color;
    unsigned int value;
    unsigned char key[4];
};

class EStringRedBlackTree
{
public:
    static EStringRedBlackTreeSentinel m_sentinel;
};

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
    static EStringRedBlackTreeNoCaseNoCaseSentinel m_sentinel;
};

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
