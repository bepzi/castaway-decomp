#ifndef COMMON_BASE_PS2_PPM_PS2CALLSTACK_H
#define COMMON_BASE_PS2_PPM_PS2CALLSTACK_H

unsigned int** GetStackPointer();
unsigned int GetCallstack(unsigned int* pReturnAddresses, unsigned int nCapacity);
unsigned int GetCallstack(unsigned int* pReturnAddresses, unsigned int nCapacity, unsigned int nSkip);
unsigned int DescribeCallstack(const unsigned int* pReturnAddresses,
                               unsigned int nCount,
                               char* pBuffer,
                               unsigned int nBufferSize);
bool IsInCallstack(unsigned int address);
bool IsCalledFrom(unsigned int nStart, unsigned int nEnd);
void PrintCallstack(const unsigned int* pReturnAddresses, unsigned int nCount);
unsigned int GetCaller();

#endif
