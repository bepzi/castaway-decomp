#include "common/engine/utility/lzsscompressor.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"

// https://web.archive.org/web/19990203141013/http://oak.oakland.edu/pub/simtelnet/msdos/arcutils/lz_comp2.zip
#define N 4096
#define F 18
#define THRESHOLD 2
#define NIL N

static unsigned long textsize = 0;
static unsigned long codesize = 0;
static unsigned char* text_buf;
static int match_position;
static int match_length;
static unsigned short* lson;
static unsigned short* rson;
static unsigned short* dad;
static unsigned char* gInBuffer = NULL;
static unsigned char* gInBufferEnd = NULL;
static unsigned char* gOutBuffer = NULL;
static unsigned char* gOutBufferEnd = NULL;
static bool gIsOutBufferFull = false;

static inline int GetByte()
{
    if (gInBuffer == gInBufferEnd)
    {
        return -1;
    }
    return *gInBuffer++;
}

static inline void PutByte(int c)
{
    if (gOutBuffer == gOutBufferEnd)
    {
        gIsOutBufferFull = true;
    }
    else
    {
        *gOutBuffer++ = c;
    }
}

static inline void InitTree()
{
    for (int i = N + 1; i <= N + 256; i++)
    {
        rson[i] = NIL;
    }

    for (int i = 0; i < N; i++)
    {
        dad[i] = NIL;
    }
}

static void InsertNode(int r)
{
    int i;
    int cmp = 1;
    unsigned char* key = &text_buf[r];
    int p = N + 1 + key[0];
    rson[r] = lson[r] = NIL;
    match_length = 0;

    for (;;)
    {
        if (cmp >= 0)
        {
            if (rson[p] != NIL)
            {
                p = rson[p];
            }
            else
            {
                rson[p] = r;
                dad[r] = p;
                return;
            }
        }
        else
        {
            if (lson[p] != NIL)
            {
                p = lson[p];
            }
            else
            {
                lson[p] = r;
                dad[r] = p;
                return;
            }
        }

        for (i = 1; i < F; i++)
        {
            if ((cmp = key[i] - text_buf[p + i]) != 0)
            {
                break;
            }
        }
        if (i > match_length)
        {
            match_position = p;
            if ((match_length = i) >= F)
            {
                break;
            }
        }
    }

    dad[r] = dad[p];
    lson[r] = lson[p];
    rson[r] = rson[p];
    dad[lson[p]] = r;
    dad[rson[p]] = r;
    if (rson[dad[p]] == p)
    {
        rson[dad[p]] = r;
    }
    else
    {
        lson[dad[p]] = r;
    }

    dad[p] = NIL;
}

static void DeleteNode(int p)
{
    int q;
    if (dad[p] == NIL)
    {
        return;
    }

    if (rson[p] == NIL)
    {
        q = lson[p];
    }
    else if (lson[p] == NIL)
    {
        q = rson[p];
    }
    else
    {
        q = lson[p];
        if (rson[q] != NIL)
        {
            do
            {
                q = rson[q];
            } while (rson[q] != NIL);
            rson[dad[q]] = lson[q];
            dad[lson[q]] = dad[q];
            lson[q] = lson[p];
            dad[lson[p]] = q;
        }

        rson[q] = rson[p];
        dad[rson[p]] = q;
    }

    dad[q] = dad[p];
    if (rson[dad[p]] == p)
    {
        rson[dad[p]] = q;
    }
    else
    {
        lson[dad[p]] = q;
    }

    dad[p] = NIL;
}

int LZSSCompressor::Encode(unsigned char* inBuffer, int inSize, unsigned char* outBuffer, int outSize)
{
    int i;
    int c;
    int len;
    int r;
    int s;
    int last_match_length;
    int code_buf_ptr;
    unsigned char code_buf[17];
    unsigned char mask;

    gInBuffer = inBuffer;
    gInBufferEnd = inBuffer + inSize;
    gOutBuffer = outBuffer;
    gOutBufferEnd = outBuffer + outSize;
    gIsOutBufferFull = false;
    textsize = 0;
    codesize = 0;

    text_buf = (unsigned char*)MainHeap()->MallocWrapper(N + F - 1, 0);
    lson = (unsigned short*)MainHeap()->MallocWrapper((N + 1) * sizeof(*lson), 0);
    rson = (unsigned short*)MainHeap()->MallocWrapper((N + 257) * sizeof(*rson), 0);
    dad = (unsigned short*)MainHeap()->MallocWrapper((N + 1) * sizeof(*dad), 0);
    InitTree();

    code_buf[0] = 0;
    code_buf_ptr = mask = 1;
    s = 0;
    r = N - F;
    for (i = s; i < r; i++)
    {
        text_buf[i] = 0;
    }

    for (len = 0; len < F && (c = GetByte()) != -1; len++)
    {
        text_buf[r + len] = c;
    }
    if ((textsize = len) == 0)
    {
        return 0; // POTENTIAL RETAIL BUG: leaks the buffers
    }

    for (i = 1; i <= F; i++)
    {
        InsertNode(r - i);
    }

    InsertNode(r);

    do
    {
        if (match_length > len)
        {
            match_length = len;
        }
        if (match_length <= THRESHOLD)
        {
            match_length = 1;
            code_buf[0] |= mask;
            code_buf[code_buf_ptr++] = text_buf[r];
        }
        else
        {
            code_buf[code_buf_ptr++] = match_position;
            code_buf[code_buf_ptr++] = (((match_position >> 4) & 0xf0) | (match_length - (THRESHOLD + 1)));
        }

        if ((mask <<= 1) == 0)
        {
            for (i = 0; i < code_buf_ptr; i++)
            {
                PutByte(code_buf[i]);
            }

            codesize += code_buf_ptr;
            code_buf[0] = 0;
            code_buf_ptr = mask = 1;
        }

        last_match_length = match_length;
        for (i = 0; i < last_match_length && (c = GetByte()) != -1; i++)
        {
            DeleteNode(s);
            text_buf[s] = c;
            if (s < F - 1)
            {
                text_buf[s + N] = c;
            }

            s = (s + 1) & (N - 1);
            r = (r + 1) & (N - 1);
            InsertNode(r);
        }

        while (i++ < last_match_length)
        {
            DeleteNode(s);
            s = (s + 1) & (N - 1);
            r = (r + 1) & (N - 1);
            if (--len)
            {
                InsertNode(r);
            }
        }
    } while (len > 0);

    if (code_buf_ptr > 1)
    {
        for (i = 0; i < code_buf_ptr; i++)
        {
            PutByte(code_buf[i]);
        }

        codesize += code_buf_ptr;
    }

    MainHeap()->Free(text_buf);
    MainHeap()->Free(lson);
    MainHeap()->Free(rson);
    MainHeap()->Free(dad);

    if (gIsOutBufferFull)
    {
        return -1;
    }

    return codesize;
}

int LZSSCompressor::Decode(unsigned char* inBuffer, int inSize, unsigned char* outBuffer, int outSize)
{
    int i;
    int j;
    int c;

    gInBuffer = inBuffer;
    gInBufferEnd = inBuffer + inSize;
    gOutBuffer = outBuffer;
    gOutBufferEnd = outBuffer + outSize;
    gIsOutBufferFull = false;
    textsize = 0;
    codesize = 0;

    text_buf = (unsigned char*)MainHeap()->MallocWrapper(N + F - 1, 0);
    for (i = 0; i < N - F; i++)
    {
        text_buf[i] = 0;
    }

    int r = N - F;
    unsigned int flags = 0;

    for (;;)
    {
        if (((flags >>= 1) & 256) == 0)
        {
            if ((c = GetByte()) == -1)
            {
                break;
            }

            flags = c | 0xff00;
        }

        if (flags & 1)
        {
            if ((c = GetByte()) == -1)
            {
                break;
            }

            PutByte(c);
            text_buf[r++] = c;
            r &= (N - 1);
        }
        else
        {
            if ((i = GetByte()) == -1)
            {
                break;
            }
            if ((j = GetByte()) == -1)
            {
                break;
            }

            i |= ((j & 0xf0) << 4);
            j = (j & 0x0f) + THRESHOLD;
            for (int k = 0; k <= j; k++)
            {
                c = text_buf[(i + k) & (N - 1)];
                PutByte(c);
                text_buf[r++] = c;
                r &= (N - 1);
            }
        }
    }

    MainHeap()->Free(text_buf);
    if (gIsOutBufferFull)
    {
        return -1;
    }

    return gOutBuffer - outBuffer;
}
