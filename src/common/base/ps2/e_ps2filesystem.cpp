#include "common/base/ps2/e_ps2filesystem.h"
#include "common/base/core/e_globalmanager.h"

EPs2FileSystem::EPs2FileSystem() {}

EPs2FileSystem::~EPs2FileSystem()
{
    if (!EGlobalManager::m_shutdownComplete)
    {
        EGlobalManager::Shutdown();
    }
}
