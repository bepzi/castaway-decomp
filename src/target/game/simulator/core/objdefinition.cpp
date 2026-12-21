#include "target/game/simulator/qdata/objdefinition.h"

void ObjDefinition::GetMultiTileOffsets(int* x, int* y) const
{
    *x = subIndex >> 8;
    *y = subIndex & 0xff;
}

signed short ObjDefinition::GetSubIndex(int x, int y) { return (x << 8) | (unsigned char)y; }
