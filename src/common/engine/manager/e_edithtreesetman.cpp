#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "common/base/core/e_vec3.h"

EEdithTreeSetMan _edithtreesetman;

struct EEnvironman
{
    EEnvironman() : m_vWind(0.0f) {}

    EVec3 m_vWind;
    bool m_bIsWindy;
};
EEnvironman _environman;

EAHeap* EEdithTreeSetMan::GetHeap() { return ResourceHeap(); }

EResource* EEdithTreeSetMan::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    EREdithTreeSet* pRes = new EREdithTreeSet;
    pRes->SetResId(id);
    pRes->Load(pFile, uLength);
    return pRes;
}
