#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_DISPLAY_APTDISPLAYLISTSTATE_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_DISPLAY_APTDISPLAYLISTSTATE_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState_enums.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "common/base/e_standard_macros.h"

class AptCIH;
struct AptCharacter;
struct AptCharacterInst;
struct AptControl;
struct AptEventActionSet;
struct AptMatrix;
struct AptMovieclipInformation;
class AptValue;
struct AptnCXForm;
class EAStringC;

struct AptDisplayListState
{
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void findInst(int nDepth, const EAStringC* pName, AptCIH** ppPrev, AptCIH** ppItem);
    void validateLinks() const;
    void RegisterReferences(const AptValue* pFrom) const;
    AptCIH* insert(AptCIH* pPrev, AptCIH* pNewItem);
    AptCIH* insert(int nDepth, AptVirtualFunctionTable_Indices eType, AptCharacterInst* pInst);
    AptCIH* insert(int nDepth, AptCIH* pItem);
    AptCIH* remove(int nDepth);
    static AptCIH* remove(AptCIH* pItem);
    void GetMovieclipInfo(AptMovieclipInformation* pMCInfo);
    AptDisplayListState();
    ~AptDisplayListState();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    AptCIH* pHead;
};

struct AptPseudoData_t
{
    AptPseudoData_t(AptControl* pNewControl, int nFrame, AptCharacter* pNewCharacter);
    ~AptPseudoData_t()
    {
        pCharacter = NULL;
        matrix = NULL;
        ncxform = NULL;
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    AptCharacter* pCharacter;
    AptMatrix* matrix;
    AptnCXForm* ncxform;
    AptEventActionSet* pActions;
    float fRatio;
    int eFlags;
    int nFrameCreated : 16;
    int nClipDepth : 16;
};

struct AptPseudoCIH_t
{
    AptPseudoCIH_t(AptControl* pNewControl, int nFrame, int nNewDepth, AptCharacter* pNewCharacter);
    ~AptPseudoCIH_t()
    {
        pControl = NULL;
        pNext = NULL;
        pPrev = NULL;
        if (pControlInfo)
        {
            SAFE_DELETE(pControlInfo);
        }
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    AptControl* pControl;
    AptPseudoData_t* pControlInfo;
    AptPseudoCIH_t* pNext;
    AptPseudoCIH_t* pPrev;
    int nDepth;
};

class AptPseudoDisplayList
{
public:
    AptPseudoDisplayList(AptCIH* pParent)
    {
        pHead = new AptPseudoCIH_t(NULL, 0, 0, NULL);
        pParentCIH = pParent;
    }
    ~AptPseudoDisplayList()
    {
        ClearList();
        delete pHead;
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void ClearList();
    void FindInst(int nDepth, AptPseudoCIH_t** ppPrev, AptPseudoCIH_t** ppItem);
    void Insert(AptPseudoCIH_t* pItem);
    void Insert(AptPseudoCIH_t* pPrev, AptPseudoCIH_t* pItem);
    void Remove(AptPseudoCIH_t* pItem);
    static AptVirtualFunctionTable_Indices CharTypeToAptVFT(AptCharacterType eType)
    {
        switch (eType)
        {
            case AptCharacterType_Sprite:
                return AptVFT_CharacterSpriteInst;
            case AptCharacterType_Button:
                return AptVFT_CharacterButtonInst;
            case AptCharacterType_Text:
                return AptVFT_CharacterTextInst;
            case AptCharacterType_Shape:
                return AptVFT_CharacterShapeInst;
            default:
                return AptVFT_None;
        }
    }
    AptPseudoCIH_t* GetFirstItem() { return pHead->pNext; }

    AptCIH* GetParentSprite() { return pParentCIH; }

private:
    AptPseudoCIH_t* pHead;
    AptCIH* pParentCIH;
};

#endif
