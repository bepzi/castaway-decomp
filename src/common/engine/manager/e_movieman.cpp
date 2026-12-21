#include "common/engine/manager/e_movieman.h"
#include "common/engine/resource/e_rmovie.h"
#include "common/base/core/e_file.h"

EMovieMan _movieman;

EResource* EMovieMan::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    unsigned int start = pFile->Tell();
    ERMovie* pMovie = new ERMovie(pFile, start, uLength, m_movieId);
    pMovie->SetResId(id);
    unsigned int curr = pFile->Tell();
    pFile->Seek(uLength - (curr - start), EFile::ST_CURRENT);
    return pMovie;
}
