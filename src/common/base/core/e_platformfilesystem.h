#ifndef COMMON_BASE_CORE_E_PLATFORMFILESYSTEM_H
#define COMMON_BASE_CORE_E_PLATFORMFILESYSTEM_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcfilesystem.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2filesystem.h"
#else
#error "_eorFileSys is not declared for this platform"
#endif

#endif
