#ifndef COMMON_ENGINE_RESOURCE_QD_IMAGE_H
#define COMMON_ENGINE_RESOURCE_QD_IMAGE_H


template <class T>
struct ERQTable
{
    const char* pName;
    const T* pData;
    const char* const* ppRowNames;
    unsigned int uNumRows;
    unsigned int uRowSize;
};

struct QD_IMAGE
{
    int structVersion;
    const char* pName;
    unsigned int uNumTables;
    int dbRevision;
    int reserved1;
    int reserved2;
    ERQTable<void> table[1];
};

#endif
