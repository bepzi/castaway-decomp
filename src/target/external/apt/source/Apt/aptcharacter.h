#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTCHARACTER_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTCHARACTER_H

#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState_enums.h"
#include "target/external/apt/source/Apt/aptmatrix.h"
#include "target/external/apt/source/Apt/aptcharactersprite.h"
#include "target/external/apt/source/Apt/Display/aptcxform.h"
#include "target/external/apt/source/Apt/aptactionblock.h"
#include "target/external/apt/source/Apt/aptexport.h"
#include <string.h>
#include "aptimport.h"

class AptCIH;
struct AptCharacter;
struct AptConstFile;
struct AptExport;
struct AptImport;
struct AptRenderingContext;

struct AptCharacterShape
{
    AptRect rBounds;
    void* zID;
};

struct AptCharacterMorph
{
    AptCharacter* pStartCharacter;
    AptCharacter* pEndCharacter;
};

struct AptCharacterText
{
    AptRect rBounds;
    int nFontID;
    AptStringAlignment eAlignment;
    unsigned int nColour;
    float fFontHeight;
    int bReadOnly;
    int bMultiLine;
    int bWordWrap;
    char* szInitialText;
    char* szVariable;
};

struct AptCharacterFont
{
    char* szName;
    int nGlyphs;
    AptCharacter** apGlyphs;
};

struct AptCharacterButtonSound
{
    AptCharacter* pOverUpToIdle;
    AptCharacter* pIdleToOverUp;
    AptCharacter* pOverUpToOverDown;
    AptCharacter* pOverDownToOverUp;
};

struct AptActionConditionBlock
{
    static const int kKeyPressShift = 9;
    static const int kKeyPressMask = 0x7F;

    int nConditions;
    AptActionBlock actions;
};

struct AptCharacterGlyphEntry
{
    short nIndex;
    short nAdvance;
};

struct AptCharacterStaticTextRecords
{
    int nFontID;
    AptCXForm cxform;
    float fXOffset;
    float fYOffset;
    float fScale;
    int nGlyphs;
    AptCharacterGlyphEntry* aGlyphs;
};

struct AptCharacterButtonRecord
{
    AptCharacterButtonRecordState eStates;
    AptCharacter* pCharacter;
    int nLayer;
    AptMatrix matrix;
    AptCXForm cxform;
};

struct AptCharacterButton
{
    int bIsMenu;
    AptRect mHitTestBoundingRect;
    int mHitTestTriangles;
    int mHitTestVertexCount;
    float* mHitTestVertexTable;
    short* mHitTestIndexTable;
    int nButtonRecords;
    AptCharacterButtonRecord* aButtonRecords;
    int nActionConditions;
    AptActionConditionBlock* aActionConditions;
    AptCharacterButtonSound* pButtonSound;
};

struct AptCharacterSound
{ void* zID; };

struct AptCharacterBitmap
{ void* zID; };

struct AptCharacterStaticText
{
    AptRect rBounds;
    AptMatrix matrix;
    int nFontRecords;
    AptCharacterStaticTextRecords* aRecords;
};

struct AptCharacterAnimation : public AptCharacterSprite
{
    void Fixup(void* pData, AptConstFile* pConstFile, void* pUserData);
    void Resolve(void* pData, AptConstFile* pConstFile, void* pUser);
    int UnmapCharacter(AptCharacter* pCharacter);
    int IsImport(int nID);
    void Unresolve(void* pData);
    void Link(AptCharacter* pMain, void* pUserData);
    int GetIDFromImportFile(int nImportIndex);
    void ExecuteInitActions(AptCIH* pInst, int nID);
    void ExecuteInitAction(AptCIH* pInst, int nID);
    void ExportClassDefinitionAssets(AptCIH* pInst);

    int nCharacters;
    AptCharacter** apCharacters;
    unsigned int nWidth;
    unsigned int nHeight;
    unsigned int nMillisecondsPerFrame;
    int nImports;
    AptImport* aImports;
    int nExports;
    AptExport* aExports;
    int nCurrentConstantIndex;
};

struct AptCharacter
{
    void render(AptRenderingContext* pRenderingContext, AptMaskRenderOperation eMaskOperation, AptMatrix* pMatrix);
    void _getBoundingRect(AptRenderingContext* pRenderingContext, AptRect* pRect, AptMatrix* pMatrix);

    AptCharacterType eType;
    AptCharacter* pParentAnim;

    union
    {
        AptCharacterShape shape;
        AptCharacterMorph morph;
        AptCharacterText text;
        AptCharacterFont font;
        AptCharacterButton button;
        AptCharacterSprite sprite;
        AptCharacterSound sound;
        AptCharacterBitmap bitmap;
        AptCharacterAnimation animation;
        AptCharacterStaticText statictext;
    };
};

#include "target/external/apt/source/Apt/_AptLoad.h"

#endif
