#ifndef COMMON_ENGINE_RESOURCE_E_RMOVIE_H
#define COMMON_ENGINE_RESOURCE_E_RMOVIE_H

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_movieman.h"

class EFile;
class EMovie;
#include "common/engine/graphics/e_movie.h"

class ERMovie : public EResource
{
public:
    virtual ~ERMovie();
    ERMovie(EFile* pFile, unsigned int start, unsigned int length, unsigned int id);
    void Start(int x, int y);
    void Stop();
    void Reset();
    void Update();
    bool IsFinished();

protected:
    EFile* m_pFile;
    unsigned int m_Start;
    unsigned int m_Length;
    unsigned int m_movieId;
    EMovie* m_pMovie;
};

#endif
