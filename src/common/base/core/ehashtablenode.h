#ifndef COMMON_BASE_CORE_EHASHTABLENODE_H
#define COMMON_BASE_CORE_EHASHTABLENODE_H

struct EHashTableNode
{
    EHashTableNode* pListLast;
    EHashTableNode* pListNext;
    EHashTableNode* pEntryNext;
    unsigned int key;
    unsigned int value;
};

#endif
