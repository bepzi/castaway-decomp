#ifndef COMMON_ENGINE_PS2_E_PS2UTIL_H
#define COMMON_ENGINE_PS2_E_PS2UTIL_H

class EPs2RenderLog
{
public:
    EPs2RenderLog();
    void Init(int size);
    void Open();
    void Close();
    void Write(const void* pData, int size);
    void Flush();

private:
    void WriteFile(const void* pData, int size);

    int m_size;
    char* m_pBuffer;
    int m_used;
    int m_file;
    int m_unknown16;
    int m_unknown20;
    int m_unknown24;
    int m_unknown28[3];
};

class EPs2Util
{
public:
    EPs2Util() {}
    static void KanjiToAscii(const short* pKanji, char* pText, int length);
    static char KanjiToAscii(short kanji);
    static void AsciiToKanji(const char* pText, short* pKanji, int length);
    static short SwapKanji(short kanji);
    static short AsciiToKanji(char ascii);
};

extern EPs2Util _ps2Util;
extern EPs2RenderLog _ps2RenderLog;

#endif
