#include "common/engine/resource/e_raudiostream.h"
#include "common/engine/manager/e_audiostreamman.h"
#include "common/base/core/e_file.h"

EAudioStreamManager _audiostreamman;

EResource* EAudioStreamManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    unsigned int start = pFile->Tell();
    ERAudioStream* pStream = new ERAudioStream(pFile, start, start + uLength - 1);
    pStream->SetResId(id);
    pFile->Seek(uLength, EFile::ST_CURRENT);
    return pStream;
}
