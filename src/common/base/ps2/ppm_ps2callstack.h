#ifndef COMMON_BASE_PS2_PPM_PS2CALLSTACK_H
#define COMMON_BASE_PS2_PPM_PS2CALLSTACK_H

unsigned int GetCallstack(unsigned int* pReturnAddresses, unsigned int nCapacity);
unsigned int DescribeCallstack(const unsigned int* pReturnAddresses,
                               unsigned int nCount,
                               char* pBuffer,
                               unsigned int nBufferSize);

#endif
