#include "common/engine/ps2/e_ps2util.h"
#include "common/base/e_standard_heap.h"
#include "common/base/stdio/ea_printf.h"
#include <sifdev.h>
#include <string.h>

static const int kLogAlignment = 64;
static const int kKanjiZero = 0x824F;
static const int kKanjiUpperA = 0x8260;
static const int kKanjiLowerA = 0x8281;
static const int kKanjiSpace = 0x8140;

struct EKanjiCode
{
    unsigned short kanji;
    unsigned short ascii;
};

static EKanjiCode s_kanjiSymbols[] = { { 0x8150, '~' } };
static EKanjiCode s_kanjiRanges[] = { { kKanjiZero, '0' }, { kKanjiUpperA, 'A' }, { kKanjiLowerA, 'a' } };

EPs2Util _ps2Util;
EPs2RenderLog _ps2RenderLog;

EPs2RenderLog::EPs2RenderLog()
{
    m_file = 0;
    m_pBuffer = NULL;
    m_used = 0;
    m_unknown16 = 0;
    m_unknown20 = 0;
    m_unknown24 = 0;
}

void EPs2RenderLog::Init(int size)
{
    m_size = size;
    m_pBuffer = (char*)MainHeap()->MallocAlignedWrapper(size, kLogAlignment, 0, 0);
    m_used = 0;
    Printf("*******************\n\n                  Got %d bytes at %x\n\n***********************\n", size, m_pBuffer);
}

void EPs2RenderLog::Open()
{
    if (m_file)
    {
        return;
    }

    m_file = sceOpen("host0:p:renderlog.txt", SCE_WRONLY | SCE_CREAT | SCE_TRUNC);
    Printf("*******************\n\n                  Opened renderlog.txt as file %d\n\n***********************\n",
           m_file);
}

void EPs2RenderLog::Close() { sceClose(m_file); }

void EPs2RenderLog::WriteFile(const void* pData, int size) { sceWrite(m_file, pData, size); }

void EPs2RenderLog::Write(const void* pData, int size)
{
    if (m_used + size > m_size)
    {
        Flush();
    }
    memcpy(m_pBuffer + m_used, pData, size);
    m_used += size;
}

void EPs2RenderLog::Flush()
{
    if (!m_file || !m_used)
    {
        return;
    }

    Printf("Flush RM log\n");
    WriteFile(m_pBuffer, m_used);
    m_used = 0;
}

void EPs2Util::KanjiToAscii(const short* pKanji, char* pText, int length)
{
    int i;
    for (i = 0; i < length && pKanji[i]; i++)
    {
        char ascii = KanjiToAscii(pKanji[i]);
        if (!ascii)
        {
            strcpy(pText, ".Kanji.");
            return;
        }
        pText[i] = ascii;
    }
    pText[i] = 0;
}

char EPs2Util::KanjiToAscii(short kanji)
{
    int code = ((kanji & 0xFF) << 8) | ((kanji >> 8) & 0xFF);
    if (code >= kKanjiZero && code < kKanjiZero + 10)
    {
        return code - kKanjiZero + '0';
    }
    if (code >= kKanjiUpperA && code < kKanjiUpperA + 26)
    {
        return code - kKanjiUpperA + 'A';
    }
    if (code >= kKanjiLowerA && code < kKanjiLowerA + 26)
    {
        return code - kKanjiLowerA + 'a';
    }
    return code == kKanjiSpace ? ' ' : 0;
}

void EPs2Util::AsciiToKanji(const char* pText, short* pKanji, int length)
{
    int i;
    for (i = 0; i < length && pText[i]; i++)
    {
        pKanji[i] = AsciiToKanji(pText[i]);
    }
    pKanji[i] = 0;
}

short EPs2Util::SwapKanji(short kanji) { return (kanji << 8) | ((kanji >> 8) & 0xFF); }

short EPs2Util::AsciiToKanji(char ascii)
{
    if (ascii == ' ')
    {
        return SwapKanji(kKanjiSpace);
    }
    for (unsigned int i = 0; i < sizeof(s_kanjiSymbols) / sizeof(s_kanjiSymbols[0]); i++)
    {
        if (ascii == s_kanjiSymbols[i].ascii)
        {
            return SwapKanji(s_kanjiSymbols[i].kanji);
        }
    }

    int range;
    if (ascii >= '0' && ascii <= '9')
    {
        range = 0;
    }
    else if (ascii >= 'A' && ascii <= 'Z')
    {
        range = 1;
    }
    else if (ascii >= 'a' && ascii <= 'z')
    {
        range = 2;
    }
    else
    {
        Printf("bad ASCII code 0x%x\n", ascii);
        return SwapKanji(kKanjiSpace);
    }
    return SwapKanji(s_kanjiRanges[range].kanji + ascii - s_kanjiRanges[range].ascii);
}
