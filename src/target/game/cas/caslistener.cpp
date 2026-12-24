#include "target/game/cas/caslistener.h"
#include "target/game/cas/casevent.h"
#include "target/game/cas/caseventchangefocus.h"
#include <EASTL/vector.h>
#include "target/game/cas/caseventresetcharacter.h"
#include "target/game/cas/caseventstorecharacter.h"

void CasListener::HandleEvent(const CasEvent& event)
{
    switch (event.GetCategory())
    {
        case CasEvent::CATEGORY_CHANGE_FOCUS:
            HandleEventChangeFocus((const CasEventChangeFocus&)event);
            break;
        case CasEvent::CATEGORY_CHANGE_CHAR:
            HandleEventChangeCharacter((const CasEventChangeCharacter&)event);
            break;
        case CasEvent::CATEGORY_INIT_CHAR:
            HandleEventInitCharacter((const CasEventInitCharacter&)event);
            break;
        case CasEvent::CATEGORY_RESET_CHAR:
            HandleEventResetCharacter((const CasEventResetCharacter&)event);
            break;
        case CasEvent::CATEGORY_STORE_CHAR:
            HandleEventStoreCharacter((const CasEventStoreCharacter&)event);
            break;
        case CasEvent::CATEGORY_MORPH_CHAR:
            HandleEventMorphCharacter((const CasEventMorphCharacter&)event);
            break;
        case CasEvent::CATEGORY_RESET_CHAR_DRAW:
            HandleEventResetCharacterDraw((const CasEventResetCharacterDraw&)event);
            break;
        case CasEvent::CATEGORY_SET_MORPH_REGION:
            HandleEventSetMorphRegion((const CasEventSetMorphRegion&)event);
            break;
    }
}
