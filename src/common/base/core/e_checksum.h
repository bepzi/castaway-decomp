#ifndef COMMON_BASE_CORE_E_CHECKSUM_H
#define COMMON_BASE_CORE_E_CHECKSUM_H

class EChecksum
{
public:
    static unsigned int Compute(const void* data, int len);
    static unsigned int Compute(const char* str);
    static unsigned int ComputeSymbol(const char* str, unsigned int seed);
    static unsigned int Update(const char* str, unsigned int crc);
    static unsigned int ComputeLower(const char* str);

    static unsigned int m_table[256];
};

#endif
