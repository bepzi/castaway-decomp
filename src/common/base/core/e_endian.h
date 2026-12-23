#ifndef COMMON_BASE_CORE_E_ENDIAN_H
#define COMMON_BASE_CORE_E_ENDIAN_H

#include <EABase/eabase.h>

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#define EA_FROM_LE16(x) (x)
#define EA_FROM_LE32(x) (x)
#else
#define EA_FROM_LE16(x) ((unsigned short)(((x) >> 8) | ((x) << 8)))
#define EA_FROM_LE32(x) (((((x) >> 24) & 0xFF) | (((x) >> 8) & 0xFF00)) | (((x) << 24) | (((x) << 8) & 0xFF0000)))
#endif

#endif
