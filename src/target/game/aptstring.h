#ifndef TARGET_GAME_APTSTRING_H
#define TARGET_GAME_APTSTRING_H

#include "common/base/e_standard_heap.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "common/base/e_standard_macros.h"

class AptFormat;
class AptLine;
class AptParagraph;
class AptWord;
class EMat4;
class ERC;
class ERFont;
class EVec2;
class EVec4;
union fontFXcommand;

enum aptFormat_RotMode
{
    FMTROT_NONE = 0,
    FMTROT_WORD_ROCK = 1,
    FMTROT_LETTER_ROCK = 2,
    FMTROT_LETTER_ROTATE = 3,
    FMTROT_RESTORE = 4
};

class AptFormat
{
public:
    virtual ~AptFormat();
    AptFormat(AptWord* pWord);
    void Draw(EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate);
    void ProcessParticles(ERC*, EMat4*, EVec2&, EVec2&, float, float);
    void CopyForward(AptFormat* src);

    bool m_bSize;
    bool m_bColor;
    bool m_bBlink;
    bool m_bPulse;
    aptFormat_RotMode m_RotMode;
    bool m_bParticles;
    bool m_bOutline;
    bool m_bSearchlight;
    bool m_bFormatEnabled;
    float m_fontSize;
    float m_rotStartTime;
    EVec4* m_pvBlinkCycle;
    EVec4* m_pvPulseCycle;
    float m_pulseBaseSize;
    EVec2 m_vRotVal;
    EVec4* m_pvColor;
    fontFXcommand* m_fontFXdata;
    float m_timeMarker;
    EVec3 m_vOutlineColor;
    float m_slightAngle;
    EVec3 m_vShadowColor;

    static int s_nPSystemUID;
    static EMat4 s_restoreMatrix;

private:
    AptWord* m_pWord;
};

class AptWord
{
public:
    virtual ~AptWord()
    {
        if (m_pString)
        {
            MainHeap()->Free(m_pString);
        }
        if (m_pFormat)
        {
            delete m_pFormat;
            if (m_pFormatRestore)
            {
                SAFE_DELETE(m_pFormatRestore);
            }
        }
    }
    virtual void Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate);
    virtual void InsertSpace();
    virtual void Resize(float restoreSize);
    AptWord() : m_pNext(NULL), m_pString(NULL), m_pFormat(NULL), m_pFormatRestore(NULL), m_lineFeeds(0), m_spaces(0)
    {
        m_vWordPos = EVec2(0.5f, 0.5f);
        m_vSize = EVec2(0.0f, 0.0f);
    }
    void SetWord(const unsigned short* wordOrLine, int nChar16, EVec2& vPos);
    void AddSpace();
    void AddLineFeed();
    void ForceFormat(const AptWord* carryOver);

    AptWord* m_pNext;
    AptLine* m_pLine;
    unsigned short* m_pString;
    AptFormat* m_pFormat;
    AptFormat* m_pFormatRestore;
    int m_lineFeeds;
    int m_spaces;
    EVec2 m_vWordPos;
    EVec2 m_vSize;
};

class AptShaderWord : public AptWord
{
public:
    virtual ~AptShaderWord() {}
    virtual void Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate);
    virtual void InsertSpace();
    virtual void Resize(float restoreSize);
    AptShaderWord() : m_spaceWidth(0.0f) {}
    void SetShader(int buttonIndex);

private:
    float m_spaceWidth;
    int m_buttonIndex;
};

class AptLine
{
public:
    virtual ~AptLine();
    AptLine()
    {
        m_pNext = NULL;
        m_pWordList = NULL;
    }
    void AddWord(AptWord* newWord);
    AptWord* UnlinkWord(const AptWord* pWord);
    void Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate);

    AptLine* m_pNext;
    AptWord* m_pWordList;
    AptParagraph* m_pParagraph;
};

inline AptLine::~AptLine()
{
    AptWord* word = m_pWordList;
    if (word)
    {
        while (word)
        {
            AptWord* next = word->m_pNext;
            delete word;
            word = next;
        }
    }
}

class AptParagraph
{
public:
    virtual ~AptParagraph()
    {
        Empty();
        delete m_pvColor;
    }
    AptParagraph() : m_pLineList(NULL)
    {
        m_pParagraphPos = EVec2(0.5f, 0.5f);
        m_vTextSize = EVec2(0.0f, 0.0f);
        m_pvColor = new EVec4;
        m_printWidth = 0.0f;
    }
    float GetParagraphHeight() const { return m_vTextSize.y; }
    float GetPrintWidth() const { return m_printWidth; }
    int GetLineCount() const { return m_lineCount; }
    static float GetLineGap() { return 1.0f; }
    void Draw(ERC* prc, EMat4* trans, const EVec4* colourScale, const EVec4* colourTranslate);
    void AddLine(AptLine* newLine);
    void Empty();
    void Build(EVec2& vTL, EVec2& vBR, float fontSize, EVec4& vColor, AptStringAlignment align, unsigned short* inText);
    int GetWideHexValue(const unsigned short* str, int offset, int fieldWidth) const;

    AptLine* m_pLineList;
    EVec2 m_pParagraphPos;
    EVec4* m_pvColor;
    EVec2 m_vTL;
    EVec2 m_vBR;
    float m_fontSize;
    float m_printWidth;
    AptStringAlignment m_alignment;
    EVec2 m_vTextSize;
    int m_lineCount;
};

struct AllocatedString
{
    int bUsed;
    unsigned int nColour;
    float fLeft;
    float fTop;
    float fRight;
    float fBottom;
    AptStringAlignment eAlignment;
    float fontSize;
    char* szText;
    AptParagraph* pParagraph;
};

static const int kMaxAllocStrings = 250;
extern AllocatedString allocStrings[kMaxAllocStrings];
extern ERFont* gpFont;
extern AllocatedString defaultAllocString;

#endif
