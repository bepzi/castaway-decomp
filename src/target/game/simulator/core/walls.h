#ifndef TARGET_GAME_SIMULATOR_CORE_WALLS_H
#define TARGET_GAME_SIMULATOR_CORE_WALLS_H

class FTilePt;
class FTileRect;

bool SectWall(FTileRect* testRect, int inLevel);
bool CheckWallFlags(const FTilePt& location, int level, int objDir, int wflags);

#endif
