#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTSIM_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTSIM_H

#include "target/game/simulator/core/object_enums.h"

class cXObject;
class ObjSelector;

TreeReturnCode StartFireAtObjectLoc(cXObject* obj, ObjSelector* const fireSel);
const char* GetJobHUDVariableName();
char* GetJobHUDControlName(short index);

#endif
