#ifndef TARGET_GAME_SIMULATOR_CORE_SKILLLOOKUP_H
#define TARGET_GAME_SIMULATOR_CORE_SKILLLOOKUP_H

#include "target/game/animation/sanimator2_enums.h"
#include "target/game/simulator/core/object_enums.h"

class cXObject;
class cXPerson;
class StackElem;
class AnimateNewParam;
struct AnimRef;

void InitSkillLookup();
void DestroySkillLookup();
TreeReturnCode resolveSkillForPassiveInfluence(cXObject* pObj,
                                               StackElem* elem,
                                               const AnimateNewParam* param,
                                               const AnimRef*& theSkill,
                                               bool& scale);
TreeReturnCode GetObjectAnimRef(cXObject* obj, cXPerson* p, int idx, bool useSocial, const AnimRef*& name, bool& scale);
TreeReturnCode GetPersonStockAnimRef(cXPerson* p, int idx, const AnimRef*& name);
TreeReturnCode GetGlobalAnimRef(cXPerson* p, int idx, const AnimRef*& name);
TreeReturnCode GetMiscAnimRef(cXPerson* p, int idx, const AnimRef*& name, bool& scale);
TreeReturnCode GetStdAnimRef(cXPerson* p, StdAnimIdx idx, const AnimRef*& name, bool& scale);

#endif
