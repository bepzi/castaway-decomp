#ifndef COMMON_BASE_CORE_ALLOCBLOCK_H
#define COMMON_BASE_CORE_ALLOCBLOCK_H

struct AllocBlock
{
    unsigned int m_buf;
    AllocBlock* m_next;
};

#endif
