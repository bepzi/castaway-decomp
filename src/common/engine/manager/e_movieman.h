#ifndef COMMON_ENGINE_MANAGER_E_MOVIEMAN_H
#define COMMON_ENGINE_MANAGER_E_MOVIEMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;

class EMovieMan : public EResourceManager
{
public:
    EMovieMan() { m_bSeqAccess = true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);

private:
    unsigned int m_movieId;
};

extern EMovieMan _movieman;

#endif
