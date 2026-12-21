#include "target/game/level/e_levelman.h"

EResource* ELevelManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int)
{ return ERLevel::AllocAndLoadLevel(*pFile); }
