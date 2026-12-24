#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTDISPLAYLIST_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTDISPLAYLIST_H

#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/string/EAString.h"

class AptCIH;
struct AptCXForm;
struct AptCharacter;
struct AptControlPlaceObject2;
struct AptControlRemoveObject2;
struct AptEventActionSet;
struct AptMatrix;
class AptNativeHash;
struct AptRect;
struct AptRenderingContext;
class AptValue;
struct AptnCXForm;

typedef AptPseudoCIH_t AptPseudoCIHT;

struct AptDisplayList
{
    static const int BASE_MOVIE_DEPTH = 0x4000;

    void instantiateCharacter(int nTargetDepth,
                              AptCharacter* pCharacter,
                              const AptNativeString* pName,
                              AptCIH* pParent,
                              int bForceNewInstance,
                              int nClipDepth,
                              AptCIH** ppCIH,
                              int* pbNeedNewInst);
    AptCIH* placeObjectNCXForm(AptCIH* pItem,
                               int nTargetDepth,
                               AptCharacter* pCharacter,
                               const EAStringC* pName,
                               AptCIH* pParent,
                               int bForceNewInstance,
                               int nClipDepth,
                               AptnCXForm* pnCXForm,
                               AptMatrix* pMatrix,
                               AptEventActionSet* pActions,
                               float fRatio);
    void _addToSetCaches(AptCIH* pItem, int bQueueClipEvents);
    AptCIH* placeObject(AptCIH* pItem,
                        int nTargetDepth,
                        AptCharacter* pCharacter,
                        const EAStringC* pName,
                        AptCIH* pParent,
                        int bForceNewInstance,
                        int nClipDepth,
                        AptCXForm* pCXForm,
                        AptMatrix* pMatrix,
                        AptEventActionSet* pActions,
                        float fRatio,
                        AptValue* pInitObject);
    AptCIH* placeObject(AptControlPlaceObject2* pPlaceObject2, AptCIH* pParent);
    AptCIH* placeObject(AptPseudoCIH_t* pNewItem, AptCIH* pParentSprite);
    void removeObject(AptCIH* pItem);
    void removeObject(int nDepth);
    void removeObject(AptControlRemoveObject2* pRemoveObject2);
    void removeClonedObject(AptCIH* pItem);
    AptDisplayList();
    ~AptDisplayList();
    void showMasks();
    void render(AptRenderingContext* pRenderingContext, AptMaskRenderOperation eMaskOperation);
    void _getBoundingRect(AptRenderingContext* pRenderingContext, AptRect* pRect);
    void tick();
    void clear(bool bClean = false);
    void PreDestroy();
    AptDisplayListState* getState();
    void RemoveFromDisplayList(AptNativeHash*, AptCIH* pItem);
    AptCIH* AddToDisplayList(AptNativeHash* pHash, AptPseudoCIHT* pNewControl, AptCIH* pParentCIH);
    void ReplaceDisplyListItem(AptNativeHash* pHash, AptCIH* pOriginalItem, AptPseudoCIH_t* pNewItem, AptCIH* pParent);
    void mergeState(AptPseudoDisplayList* pNewState, AptNativeHash* pOrigObject, bool bJumpAhead);
    void updateState(AptPseudoDisplayList* pNewState, AptNativeHash* pOrigObject);
    AptCIH* getInstanceAtDepth(int nDepth);

    AptDisplayListState* pState;
};

void _convertToCXForm(AptCXForm* pCXForm, AptnCXForm* pnCXForm);

#endif
