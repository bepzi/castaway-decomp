#ifndef COMMON_BASE_CORE_E_RTQUANTIZE4D_H
#define COMMON_BASE_CORE_E_RTQUANTIZE4D_H

#include "common/base/e_standard_heap.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/irtquantize.h"
#include "common/base/core/ertq4node.h"

struct ERTQ4CacheNode;
struct ERTQ4Node;
class EVec4;

struct ERTQ4CacheNode
{
    unsigned int color;
    int data;
};

class ERTQuantize4D : public IRTQuantize
{
public:
    static const int kCacheSize = 511;

public:
    virtual bool Init(unsigned int maxColors,
                      unsigned int maxMemUsage,
                      void* (*pfnAlloc)(unsigned int),
                      void (*pfnFree)(void*),
                      bool YUVColorSpace);
    virtual void AddPixel(unsigned char* pixel);
    virtual void Compute();
    virtual int GetPaletteSize();
    virtual void GetPaletteEntry(int index, unsigned char* pEntry);
    virtual int GetClosestColor(unsigned char* color);
    virtual void Deallocate();
    virtual ~ERTQuantize4D();
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    ERTQuantize4D();
    static void* DefaultAlloc(unsigned int size);
    static void DefaultFree(void* p);
    void InitializeCube();
    ERTQ4Node* InitializeNode(unsigned char id, unsigned int level, ERTQ4Node* parent, const EVec4& vMidColor);
    void FlushAdd(ERTQ4CacheNode& cn);
    void TransformToYuva(unsigned char* color, EVec4& vYuva);
    void TransformFromYuva(const EVec4& vYuva, unsigned char* color);
    void Classify(const EVec4& vColor, int count);
    void PruneLevel(ERTQ4Node* node);
    void PruneChild(ERTQ4Node* node);
    void Reduction();
    void Reduce(ERTQ4Node* node);
    void MColormap(ERTQ4Node* node);
    void ClosestColor(ERTQ4Node* node);
    unsigned short AllocNode()
    {
        if (m_nFreeNodeHead == 0)
        {
            return 0;
        }
        unsigned short idx = m_nFreeNodeHead;
        ERTQ4Node* node = &m_pNodes[idx];
        m_nFreeNodeHead = *(unsigned short*)node;
        return idx;
    }
    void FreeNode(unsigned short idx)
    {
        if (idx)
        {
            ERTQ4Node* node = &m_pNodes[idx];
            *(unsigned short*)node = m_nFreeNodeHead;
            m_nFreeNodeHead = idx;
        }
    }
    ERTQ4Node* IndexToNode(unsigned short idx) { return idx ? &m_pNodes[idx] : NULL; }
    unsigned short NodeToIndex(const ERTQ4Node* node) { return node ? (unsigned short)(node - m_pNodes) : 0; }
    void QuantizeColor(const EVec4& color, unsigned short* quantized)
    {
        quantized[0] = (unsigned short)(256.0f * color[0]);
        quantized[1] = (unsigned short)(256.0f * color[1]);
        quantized[2] = (unsigned short)(256.0f * color[2]);
        quantized[3] = (unsigned short)(256.0f * color[3]);
    }
    void DequantizeColor(const unsigned short* quantized, EVec4& color)
    {
        color[0] = quantized[0] / 256.0f;
        color[1] = quantized[1] / 256.0f;
        color[2] = quantized[2] / 256.0f;
        color[3] = quantized[3] / 256.0f;
    }

protected:
    ERTQ4CacheNode m_cache[kCacheSize];
    void* (*m_pfnAlloc)(unsigned int);
    void (*m_pfnFree)(void*);
    unsigned short m_root;
    unsigned short m_nFreeNodeHead;
    ERTQ4Node* m_pNodes;
    unsigned int m_mode;
    unsigned int m_nNodes;
    unsigned int m_maxColors;
    unsigned int m_maxNodes;
    unsigned int m_depth;
    unsigned int m_nPixels;
    unsigned int m_nColors;
    unsigned int m_pruningThreshold;
    unsigned int m_nextPruningThreshold;
    unsigned int m_shift[kMaxDepth + 1];
    unsigned int m_color_number;
    EVec4 m_colormap[kMaxColors];
    EVec4 m_vColor;
    float m_distance;
    EMat4 m_mTrans;
    EMat4 m_mInvTrans;
    bool m_YUVColorSpace;
};

#endif
