#ifndef COMMON_ENGINE_RESOURCE_E_RFONT_H
#define COMMON_ENGINE_RESOURCE_E_RFONT_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/graphics/e_fontdata.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_fontman.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"

class EFile;
class EFontSize;
class EMat4;
class ERC;
class ERShader;
class ETypeInfo;
class EVec2;
class EVec4;
class EWindow;

static const float kFontFXAngleScale = 32767.0f;

union fontFXcommand
{
    unsigned char effect;
    struct
    { unsigned char command, randomSeed, intensity, fps; } rumbleEffect;
    struct
    { unsigned char command, angle, amplitude, frequency; } waveEffect;
    struct
    {
        unsigned char command, size, spread;
        signed char position;
    } bulgeEffect;
    struct
    { unsigned char command, seed, timeLo, timeHi; } tipsyEffect;
    struct
    {
        unsigned char command, speed, pause;
        signed char position;
    } revealEffect;
    struct
    {
        unsigned char command, reserved;
        signed short angle;
    } rotateEffect;
};

enum EFontEffect
{
    FONTFX_NONE = 0,
    FONTFX_RUMBLE = 1,
    FONTFX_WAVE = 2,
    FONTFX_BULGE = 3,
    FONTFX_TIPSY = 4,
    FONTFX_REVEAL = 5,
    FONTFX_OUTLINE = 6,
    FONTFX_LETTER_ROTATE = 7,
    FONTFX_WORD_ROTATE = 8
};

enum EFontAlignX
{
    E_FAX_LEFT = 0,
    E_FAX_RIGHT = 1,
    E_FAX_CENTER = 2
};

enum EFontAlignY
{
    E_FAY_TOP = 0,
    E_FAY_BOTTOM = 1,
    E_FAY_CENTER = 2
};

enum EFontMatrixType
{
    E_MATTYPE_APPLYCHAR = 0,
    E_MATTYPE_APPLYWORD = 1
};

class ERFont : public EResource
{
public:
    E_DECLARE_TYPE(ERFont, EResource);
    virtual ~ERFont();
    virtual void Load(EFile& s);
    EVec2 GetStringSize(const char* szString, EWindow* pWin, bool bNormalized)
    { return DoGetStringSize((void*)szString, false, bNormalized, pWin); }
    EVec2 GetStringSize(const unsigned short* szString, EWindow* pWin, bool bNormalized)
    { return DoGetStringSize((void*)szString, true, bNormalized, pWin); }
    void SetColor(const EVec4& vColor) { m_vColor = vColor; }
    EVec4& GetColor() { return m_vColor; }
    void Draw(ERC* prc,
              const unsigned short* szString,
              const EVec2& vPos,
              EFontAlignX xAlign,
              EFontAlignY yAlign,
              EVec2* pvBotRightPosOut,
              EMat4* mat,
              EFontMatrixType matType,
              fontFXcommand* fxData,
              bool posNormalized)
    {
        DoDrawAlign(prc, (void*)szString, true, vPos, xAlign, yAlign, pvBotRightPosOut, mat, matType, fxData,
                    posNormalized);
    }
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void* operator new(size_t, void* p) { return p; }
    ERFont();
    void Deallocate();
    void SetSize(float ySize, float aspect, bool findClosest);
    void DoDraw(void* szString,
                bool doubleByte,
                bool snapToPixelX,
                bool snapToPixelY,
                const EVec2& vPos,
                ERC* prc,
                EVec2* pvBotRightPosOut,
                EWindow*,
                EMat4* mat,
                EVec2* pivot,
                EFontMatrixType matType,
                fontFXcommand* fxData);
    void DoDrawNormalize(void* szString,
                         bool doubleByte,
                         bool snapToPixelX,
                         bool snapToPixelY,
                         const EVec2& vPos,
                         ERC* prc,
                         EVec2* pvBotRightPosOut,
                         EWindow* pWin,
                         EMat4* mat,
                         EVec2* pivot,
                         EFontMatrixType matType,
                         fontFXcommand* fxData);
    EVec2 DoGetStringSize(void* szString, bool doubleByte, bool normalized, EWindow* pWin);
    void SnapPosToPixelNormalize(EVec2& pos, bool snapX, bool snapY, EWindow* pWin);
    void DoDrawAlign(ERC* prc,
                     void* szString,
                     bool doubleByte,
                     EVec2 vPos,
                     EFontAlignX xAlign,
                     EFontAlignY yAlign,
                     EVec2* pvBotRightPosOut,
                     EMat4* mat,
                     EFontMatrixType matType,
                     fontFXcommand* fxData,
                     bool posNormalized);
    void Draw(ERC* prc,
              const char* szString,
              const EVec2& vPos,
              EFontAlignX xAlign,
              EFontAlignY yAlign,
              EVec2* pvBotRightPosOut,
              EMat4* mat,
              EFontMatrixType matType,
              fontFXcommand* fxData,
              bool posNormalized);
    void DrawDs(ERC* prc,
                const unsigned short* szString,
                const EVec2& vPos,
                EFontAlignX xAlign,
                EFontAlignY yAlign,
                EVec2* pvBotRightPosOut,
                float fDropShadowSize,
                float fDropShadowAlpha,
                bool posNormalized);
    void LoadFont();
    void Select(ERC*);
    float GetLineSpacing(EWindow* pWin, bool normalized);
    void ProcessFontFX(fontFXcommand* fxData, EMat4* transMat, int charPos);
    static void SelectPageShader(ERC* prc, EFontPage* pPage);

    static EVec2 m_vScaler;

protected:
    EFontData m_fd;
    float m_ysize;
    float m_aspect;
    EFontSize* m_pCurrentSize;
    EVec4 m_vColor;
    int m_cPage;
};

#endif
