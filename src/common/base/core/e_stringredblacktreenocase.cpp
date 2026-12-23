#include "common/base/core/e_string.h"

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
