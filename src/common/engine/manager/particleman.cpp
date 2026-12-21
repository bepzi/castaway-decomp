#include "common/engine/manager/particleman.h"
#include "common/engine/resource/rparticle.h"
#include "common/engine/manager/effects_attachmentman.h"
#include "common/engine/manager/e_ambientscoreman.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/resource/e_raudiostream.h"
#include "common/engine/manager/e_characterman.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/manager/e_flashman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/manager/e_socialanimationsetman.h"
#include "common/engine/manager/e_soundtrackdataman.h"

ParticleManager _particleman;

EResource* ParticleManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    RParticle* pRes = new RParticle;
    pRes->SetResId(id);
    pRes->Load(pFile, uLength);
    return pRes;
}
