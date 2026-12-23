#include "common/base/core/e_rtquantize4d.h"
#include <EABase/eabase.h>
#include <float.h>

static inline void QuantizeColor(unsigned short* c, const EVec4& v)
{
    c[0] = (unsigned short)(256.0f * v[0]);
    c[1] = (unsigned short)(256.0f * v[1]);
    c[2] = (unsigned short)(256.0f * v[2]);
    c[3] = (unsigned short)(256.0f * v[3]);
}
static inline void DequantizeColor(EVec4& v, const unsigned short* c)
{
    v[0] = c[0] / 256.0f;
    v[1] = c[1] / 256.0f;
    v[2] = c[2] / 256.0f;
    v[3] = c[3] / 256.0f;
}

ERTQuantize4D::ERTQuantize4D()
{
    m_mode = kModeUninitialized;
    m_nFreeNodeHead = 1;
    m_pNodes = NULL;
}

ERTQuantize4D::~ERTQuantize4D() { Deallocate(); }

void ERTQuantize4D::Deallocate()
{
    if (m_pNodes)
    {
        m_pfnFree(m_pNodes);
        m_pNodes = NULL;
    }
    m_nFreeNodeHead = 1;
}

bool ERTQuantize4D::Init(unsigned int maxColors,
                         unsigned int maxMemUsage,
                         void* (*pfnAlloc)(unsigned int),
                         void (*pfnFree)(void*),
                         bool YUVColorSpace)
{
    EVec4 vTrans;
    EVec4 vScale;
    Deallocate();

    if (pfnAlloc && pfnFree)
    {
        m_pfnAlloc = pfnAlloc;
        m_pfnFree = pfnFree;
    }
    else
    {
        m_pfnAlloc = DefaultAlloc;
        m_pfnFree = DefaultFree;
    }

    m_maxColors = maxColors < kMaxColors ? maxColors : kMaxColors;
    m_maxNodes = maxMemUsage / sizeof(ERTQ4Node) - 1;
    m_pNodes = (ERTQ4Node*)m_pfnAlloc(m_maxNodes * sizeof(*m_pNodes));
    if (!m_pNodes)
    {
        return false;
    }

    m_nFreeNodeHead = 1;
    for (unsigned short i = 1; i < m_maxNodes; i++)
    {
        unsigned short* pNode = (unsigned short*)&m_pNodes[i];
        *pNode = (i < m_maxNodes - 1) ? i + 1 : 0;
    }
    m_nNodes = 0;

    m_mTrans.Id();
    vTrans.x = 0.0f;
    vTrans.y = 127.5f;
    vTrans.z = 127.5f;
    vTrans.w = 0.0f;
    vScale.x = 1.0f;
    vScale.y = 1.0f / 3.0f;
    vScale.z = 1.0f / 3.0f;
    vScale.w = 1.0f;

    m_mTrans[0][0] = 0.299f;
    m_mTrans[1][0] = 0.587f;
    m_mTrans[2][0] = 0.114f;
    m_mTrans[0][1] = -0.1474f;
    m_mTrans[1][1] = -0.2895f;
    m_mTrans[2][1] = 0.4369f;
    m_mTrans[0][2] = 0.615f;
    m_mTrans[1][2] = -0.515f;
    m_mTrans[2][2] = -0.1f;
    m_mTrans.PostTranslate(vTrans);
    m_mTrans.PostScale(vScale);
    m_mInvTrans.Invert(m_mTrans);

    InitializeCube();
    for (int cc = 0; cc < kCacheSize; cc++)
    {
        m_cache[cc].data = 0;
    }

    m_YUVColorSpace = YUVColorSpace;
    m_mode = kModeAddPixels;
    return true;
}

void* ERTQuantize4D::DefaultAlloc(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }

void ERTQuantize4D::DefaultFree(void* p) { MainHeap()->Free(p); }

void ERTQuantize4D::InitializeCube()
{
    ERTQ4Node* pRoot;
    m_depth = kMaxDepth;
    unsigned int number_pixels = -1;
    unsigned int max_shift = 40;
    while (number_pixels != 0)
    {
        number_pixels >>= 1;
        max_shift--;
    }

    for (unsigned int level = 0; level <= m_depth; level++)
    {
        m_shift[level] = max_shift;
        if (max_shift != 0)
        {
            max_shift--;
        }
    }

    pRoot = InitializeNode(0, 0, NULL, EVec4(255.997f));
    m_root = NodeToIndex(pRoot);
    pRoot->parent = m_root;
    pRoot->number_colors = -1;
    m_nColors = 0;
}

ERTQ4Node* ERTQuantize4D::InitializeNode(unsigned char id,
                                         unsigned int level,
                                         ERTQ4Node* parent,
                                         const EVec4& vMidColor)
{
    ERTQ4Node* node = IndexToNode(AllocNode());
    m_nNodes++;
    node->parent = NodeToIndex(parent);
    for (int i = 0; i < ERTQ4Node::kNumChildren; i++)
    {
        node->child[i] = 0;
    }

    node->id = id;
    node->level = level;
    node->children = 0;
    QuantizeColor(node->vMidColor, vMidColor);

    node->number_colors = 0;
    node->number_unique = 0;
    for (int i = 0; i < 4; i++)
    {
        node->vTotalColor[i] = 0.0f;
    }
    return node;
}

void ERTQuantize4D::AddPixel(unsigned char* pixel)
{
    unsigned int packedColor = pixel[0] | (pixel[1] << 8) | (pixel[2] << 16) | (pixel[3] << 24);
    ERTQ4CacheNode& cn = m_cache[packedColor % kCacheSize];
    if (cn.color == packedColor)
    {
        cn.data++;
        return;
    }

    if (cn.data)
    {
        FlushAdd(cn);
    }
    cn.color = packedColor;
    cn.data = 1;
}

void ERTQuantize4D::FlushAdd(ERTQ4CacheNode& cn)
{
    unsigned char color[4];
    EVec4 vYuva;
    color[0] = cn.color;
    color[1] = cn.color >> 8;
    color[2] = cn.color >> 16;
    color[3] = cn.color >> 24;
    TransformToYuva(color, vYuva);
    Classify(vYuva, cn.data);
}

void ERTQuantize4D::TransformToYuva(unsigned char* color, EVec4& vYuva)
{
    EA_ALIGNED(EVec3, vInColor, 4);
    if (m_YUVColorSpace)
    {
        vInColor.x = color[0];
        vInColor.y = color[1];
        vInColor.z = color[2];
        vYuva = vInColor * m_mTrans;
        vYuva.Clamp(0.0f, 255.0f);
    }
    else
    {
        vYuva[0] = color[0];
        vYuva[1] = color[1];
        vYuva[2] = color[2];
    }

    vYuva[3] = color[3] / 4.0f;
}

void ERTQuantize4D::TransformFromYuva(const EVec4& vYuva, unsigned char* color)
{
    if (m_YUVColorSpace)
    {
        EA_ALIGNED(EVec3, vInColor, 4) = EVec3(vYuva[0], vYuva[1], vYuva[2]);
        EVec3 vOutColor = vInColor * m_mInvTrans;
        vOutColor.Clamp(0.0f, 255.0f);
        color[0] = (unsigned char)vOutColor.x;
        color[1] = (unsigned char)vOutColor.y;
        color[2] = (unsigned char)vOutColor.z;
    }
    else
    {
        color[0] = (unsigned char)ECLAMP(vYuva[0], 0.0f, 255.0f);
        color[1] = (unsigned char)ECLAMP(vYuva[1], 0.0f, 255.0f);
        color[2] = (unsigned char)ECLAMP(vYuva[2], 0.0f, 255.0f);
    }

    color[3] = (unsigned char)ECLAMP(4.0f * vYuva[3], 0.0f, 255.0f);
}

void ERTQuantize4D::Classify(const EVec4& vColor, int count)
{
    while (m_nNodes >= m_maxNodes - kMaxDepth)
    {
        PruneLevel(IndexToNode(m_root));
        m_depth--;
    }

    ERTQ4Node* node = IndexToNode(m_root);
    unsigned short c[4];
    QuantizeColor(c, vColor);

    for (unsigned int level = 1; level <= m_depth; level++)
    {
        unsigned char id = (c[0] > node->vMidColor[0] ? 1 : 0) | (c[1] > node->vMidColor[1] ? 1 : 0) << 1 |
                           (c[2] > node->vMidColor[2] ? 1 : 0) << 2 | (c[3] > node->vMidColor[3] ? 1 : 0) << 3;
        if (node->child[id] == 0)
        {
            node->children |= 1 << id;
            EVec4 vChildMidColor;
            EVec4 vParentMidColor;
            float bisect = 255.997f / (1 << level);
            DequantizeColor(vParentMidColor, node->vMidColor);
            for (int m = 0; m < 4; m++)
            {
                vChildMidColor[m] = vParentMidColor[m] + ((id & (1 << m)) ? bisect : -bisect);
            }

            node->child[id] = NodeToIndex(InitializeNode(id, level, node, vChildMidColor));
            if (node->child[id] == 0)
            {
                return;
            }

            if (level == m_depth)
            {
                m_nColors++;
            }
        }

        node = IndexToNode(node->child[id]);
        node->number_colors += count << m_shift[level];
    }

    node->number_unique += count;
    for (int i = 0; i < 4; i++)
    {
        node->vTotalColor[i] += vColor[i] * count;
    }
}

void ERTQuantize4D::PruneLevel(ERTQ4Node* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQ4Node::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                PruneLevel(IndexToNode(node->child[id]));
            }
        }
    }

    if (node->level == m_depth)
    {
        PruneChild(node);
    }
}

void ERTQuantize4D::PruneChild(ERTQ4Node* node)
{
    ERTQ4Node* parent = IndexToNode(node->parent);
    parent->children &= ~(1 << node->id);
    parent->child[node->id] = 0;
    parent->number_unique += node->number_unique;
    for (int i = 0; i < 4; i++)
    {
        parent->vTotalColor[i] += node->vTotalColor[i];
    }

    m_nNodes--;
    FreeNode(NodeToIndex(node));
}

void ERTQuantize4D::Compute()
{
    for (int cc = 0; cc < kCacheSize; cc++)
    {
        ERTQ4CacheNode& cn = m_cache[cc];
        if (cn.data)
        {
            FlushAdd(cn);
        }
        cn.data = -1;
    }

    Reduction();
    m_nColors = 0;
    MColormap(IndexToNode(m_root));
    m_mode = kModeComputed;
}

void ERTQuantize4D::Reduction()
{
    if (m_nColors <= m_maxColors)
    {
        return;
    }

    m_nextPruningThreshold = 1;
    while (m_nColors > m_maxColors)
    {
        m_pruningThreshold = m_nextPruningThreshold;
        m_nextPruningThreshold = -1;
        m_nColors = 0;
        Reduce(IndexToNode(m_root));
    }
}

void ERTQuantize4D::Reduce(ERTQ4Node* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQ4Node::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                Reduce(IndexToNode(node->child[id]));
            }
        }
    }

    if (node->number_unique)
    {
        m_nColors++;
    }

    if (node->number_colors < m_nextPruningThreshold && node->number_colors > m_pruningThreshold)
    {
        m_nextPruningThreshold = node->number_colors;
    }

    if (node->number_colors <= m_pruningThreshold)
    {
        PruneChild(node);
    }
}

void ERTQuantize4D::MColormap(ERTQ4Node* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQ4Node::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                ERTQ4Node* child = IndexToNode(node->child[id]);
                MColormap(child);
            }
        }
    }

    if (!node->number_unique)
    {
        return;
    }

    float unique = node->number_unique;
    // clang-format off
    for (int i = 0; i < 4; i++) { m_colormap[m_nColors][i] = node->vTotalColor[i] / unique; }
    // clang-format on
    node->color_number = m_nColors++;
}

int ERTQuantize4D::GetPaletteSize() { return m_nColors; }

void ERTQuantize4D::GetPaletteEntry(int index, unsigned char* pEntry) { TransformFromYuva(m_colormap[index], pEntry); }

int ERTQuantize4D::GetClosestColor(unsigned char* color)
{
    unsigned int packedColor = color[0] | (color[1] << 8) | (color[2] << 16) | (color[3] << 24);
    unsigned int hashedColor = packedColor % kCacheSize;
    ERTQ4CacheNode& cn = m_cache[hashedColor];
    if (cn.color != packedColor || cn.data == -1)
    {
        EVec4 vColor;
        TransformToYuva(color, vColor);

        if (m_nColors <= 16)
        {
            float mindistance;
            float dist;
            unsigned int closest = 0;
            mindistance = (m_colormap[0] - vColor).MagSq();
            for (unsigned int i = 1; i < m_nColors; i++)
            {
                dist = (m_colormap[i] - vColor).MagSq();
                if (dist < mindistance)
                {
                    mindistance = dist;
                    closest = i;
                }
            }
            m_color_number = closest;
        }
        else
        {
            ERTQ4Node* node = IndexToNode(m_root);
            unsigned short c[4];
            QuantizeColor(c, vColor);

            while (true)
            {
                unsigned int id = (c[0] > node->vMidColor[0] ? 1 : 0) | (c[1] > node->vMidColor[1] ? 1 : 0) << 1 |
                                  (c[2] > node->vMidColor[2] ? 1 : 0) << 2 | (c[3] > node->vMidColor[3] ? 1 : 0) << 3;
                if (!(node->children & (1 << id)))
                {
                    break;
                }
                node = IndexToNode(node->child[id]);
            }

            m_vColor = vColor;
            m_distance = FLT_MAX;
            ClosestColor(IndexToNode(node->parent));
        }

        cn.color = packedColor;
        cn.data = m_color_number;
    }

    return cn.data;
}

void ERTQuantize4D::ClosestColor(ERTQ4Node* node)
{
    if (node->children)
    {
        for (unsigned int id = 0; id < ERTQ4Node::kNumChildren; id++)
        {
            if (node->children & (1 << id))
            {
                ClosestColor(IndexToNode(node->child[id]));
            }
        }
    }

    if (!node->number_unique)
    {
        return;
    }

    EVec4& vColor = m_colormap[node->color_number];
    float distance = (vColor - m_vColor).MagSq();
    if (distance < m_distance)
    {
        m_distance = distance;
        m_color_number = node->color_number;
    }
}
