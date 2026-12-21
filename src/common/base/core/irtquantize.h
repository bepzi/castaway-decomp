#ifndef COMMON_BASE_CORE_IRTQUANTIZE_H
#define COMMON_BASE_CORE_IRTQUANTIZE_H

class IRTQuantize
{
public:
    virtual bool Init(unsigned int maxColors,
                      unsigned int maxMemUsage,
                      void* (*)(unsigned int),
                      void (*)(void*),
                      bool YUVColorSpace) = 0;
    virtual void AddPixel(unsigned char*) = 0;
    virtual void Compute() = 0;
    virtual int GetPaletteSize() = 0;
    virtual void GetPaletteEntry(int, unsigned char*) = 0;
    virtual int GetClosestColor(unsigned char*) = 0;
    virtual void Deallocate() = 0;
};

#endif
