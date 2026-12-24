#include "target/game/simulator/core/soundinfo.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "target/game/simulator/core/sndinfo.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"

bool SoundInfo::GetSoundEventName(StringBuffer& name) const
{
    if (soundEventID == 0)
    {
        name.copy("Unknown");
        return false;
    }
    name.copy(soundEventName.c_str());
    return true;
}

bool QuickDataSoundInfo::LoadFromDataID(const ObjectDataID& id)
{
    m_objDataID = id;
    soundEventName.erase();
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    const ResFile* pData = file->GetResFileData();
    if (pData == NULL)
    {
        return false;
    }

    const SndInfo* sndInfo = FindRes<const SndInfo>(pData->FWAV.begin(), pData->FWAV.end(), id.GetResourceID());
    if (sndInfo)
    {
        soundEventID = sndInfo->sndEventID;
        return true;
    }

    soundEventID = 0;
    return false;
}

IMPLEMENT_CONSOLE_UNKNOWN(QuickDataSoundInfo, kIID_SoundInfo)
