#include "target/game/level/ll.h"
#include "target/game/level/llnode.h"

extern "C" void LLRemoveNode(LL* pList, LLNode* pNode)
{
    if (pNode == pList->pHead)
    {
        pList->pHead = pNode->pNext;
        if (pList->pHead == NULL)
        {
            pList->pTail = NULL;
        }
    }
    else if (pNode == pList->pTail)
    {
        pList->pTail = pNode->pPrev;
    }

    if (pNode->pPrev)
    {
        pNode->pPrev->pNext = pNode->pNext;
    }
    if (pNode->pNext)
    {
        pNode->pNext->pPrev = pNode->pPrev;
    }

    pList->nNumElements--;
    if (pList->nNumElements < 0)
    {
        pList->nNumElements = 0;
    }

    pNode->pNext = NULL;
    pNode->pPrev = NULL;
}
