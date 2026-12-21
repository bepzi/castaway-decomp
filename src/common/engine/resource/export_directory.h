#ifndef COMMON_ENGINE_RESOURCE_EXPORT_DIRECTORY_H
#define COMMON_ENGINE_RESOURCE_EXPORT_DIRECTORY_H


struct EXPORT_DIRECTORY
{
    unsigned int uDirSize;
    unsigned int uOffsImage;
    unsigned int uImageSize;
    unsigned int uOffsFixup;
    unsigned int uFixupSize;
    unsigned int uDefLoadAddr;
};

#endif
