#ifndef TARGET_GAME_UI_TARGETS_CAS_GRID_TARGET_H
#define TARGET_GAME_UI_TARGETS_CAS_GRID_TARGET_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/caslistener.h"
#include "target/game/cas/casmediator.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/simulator/qdata/createsimdata.h"
#include "target/game/ui/core/uibase.h"

class CasSimDescription;
class ERShader;

class CASGridTarget : public UIObjectBase, public CasListener
{
public:
    static const int kNumIconShaders = 16;
    static const size_t kGRID_STRING_ELEMENT_SIZE = 3;
    static char* const GridGadgetShaderTable[kNumIconShaders];

public:
    virtual void SetVariable(const char* szVar, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char*);
    virtual void Update();
    virtual ~CASGridTarget();
    int GetHighlightedOption()
    {
        if (m_highlightOption >= 0 && m_highlightOption < (int)m_partList.size())
        {
            return m_partList[m_highlightOption].m_nClothingSetIndex;
        }
        return -1;
    }
    signed short GetHighlightedClothingItemInstanceID()
    {
        if (m_highlightOption >= 0 && m_highlightOption < (int)m_partList.size())
        {
            return m_partList[m_highlightOption].m_nClothingItemInstanceID;
        }
        return 0;
    }
    bool GetIsHighlightedOptionDeletable()
    {
        if (m_highlightOption >= 0 && m_highlightOption < (int)m_partList.size())
        {
            return (m_partList[m_highlightOption].m_nFlags & Sim::ClothingSetIndexInfo::kFlagUndeletable) == 0 ? true :
                                                                                                                 false;
        }
        return false;
    }
    bool IsCharacterMale()
    {
        if (GetMediator() != NULL)
        {
            return GetMediator()->GetEditSimDescription()->GetFlag(kCharacterFlagMale);
        }
        return false;
    }
    CASGridTarget(CasMediator& mediator);
    void Initialize();
    void SubGetLocalizable(const char* szVar, unsigned short* wideStr, int stringSize);
    bool IsOptionAvailable(int option);
    bool ConvertUiFocusToBodyPart(unsigned int focus, Character::eBodyPart& bodyPart);
    bool ConvertUiFocusToBodyTextureType(unsigned int focus, Sim::eTattooLocation& tattooLocation);
    Character::eBodyPart GetCurrentUIFocusBodyPart();
    char* GetNewInventoryList();
    char* GetDeletableList();
    bool ConvertCurUIFocusToChangeEvent(int& changeEvent);
    int ConvertCurUIFocusToCharDescriptionField(CasSimDescription* pSimDesc);
    void CreateSelectionShaders();

private:
    int m_highlightOption;
    int m_startOption;
    int m_totalOptions;
    int m_partUIFocus;
    int m_buttonFilter;
    ERShader* m_pIconShaders[kNumIconShaders];
    ERShader* m_pBlankShader;
    eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator> m_partList;
    bool m_partUIFocusIsMale;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
