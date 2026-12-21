#ifndef TARGET_GAME_EFLOORTILESTRIP_H
#define TARGET_GAME_EFLOORTILESTRIP_H

#include "target/game/ifloor.h"

struct EFloorTileStrip
{
    EFloorStripInfo m_strip;
    int m_numVertices;
    void* m_vertexData;
    int m_vertexDataSize;
};

#endif
