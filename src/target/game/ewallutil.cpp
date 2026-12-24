#include "target/game/ewallutil.h"
#include "common/base/core/e_vector.h"
#include "target/game/eroom_enums.h"
#include "target/game/global.h"
#include "target/game/walltile.h"
#include "target/game/interactor/floortile.h"
#include <string.h>
#include "target/game/assets/models.h"

TileWallsSegment s_wallConfigIdMap[kNumTileWallsSegments] = { kBottomLeft, kTopRight, kBottomRight,
                                                              kTopLeft,    kVertDiag, kHorizDiag };

EWallSetup g_wallConfigs[kNumTileWallsSegments] = {
    EWallSetup(0.5f, 0.0f, 0.0f),  EWallSetup(0.0f, -0.5f, 2.0f), EWallSetup(0.0f, 0.5f, 2.0f),
    EWallSetup(-0.5f, 0.0f, 0.0f), EWallSetup(0.0f, 0.0f, 2.0f),  EWallSetup(0.0f, 0.0f, 0.0f),
};

WallTable g_wallTable = {
    { { kModel_wall_straight, kModel_wall_straight_both_extends, kModel_wall_straight_right_extends,
        kModel_wall_straight_left_extends, kModel_wall_straight_right_cap, kModel_wall_straight_left_cap,
        kModel_wall_straight_bothcap, kModel_wall_straight_right_extends_cap, kModel_wall_straight_left_extends_cap },
      ePortalNone },
    {
        { { kModel_wall_straight_door, kModel_wall_straight_door_both_extends, kModel_wall_straight_door_right_extends,
            kModel_wall_straight_door_left_extends, kModel_wall_straight_door_right_cap,
            kModel_wall_straight_door_left_cap, kModel_wall_straight_door_bothcap,
            kModel_wall_straight_door_right_extends_cap, kModel_wall_straight_door_left_extends_cap },
          ePortalNone },
        { { kModel_wall_straight_door_double_left, kModel_wall_straight_door_double_left_both_extends,
            kModel_wall_straight_door_double_left_right_extends, kModel_wall_straight_door_double_left_left_extends,
            kModel_wall_straight_door_double_left_right_cap, kModel_wall_straight_door_double_left_left_cap,
            kModel_wall_straight_door_double_left_bothcap, kModel_wall_straight_door_double_left_right_extends_cap,
            kModel_wall_straight_door_double_left_left_extends_cap },
          ePortalNone },
        { { kModel_wall_straight_door_double, kModel_wall_straight_door_double_both_extends,
            kModel_wall_straight_door_double_right_extends, kModel_wall_straight_door_double_left_extends,
            kModel_wall_straight_door_double_right_cap, kModel_wall_straight_door_double_left_cap,
            kModel_wall_straight_door_double_bothcap, kModel_wall_straight_door_double_right_extends_cap,
            kModel_wall_straight_door_double_left_extends_cap },
          ePortalNone },
        { { kModel_wall_straight_door_double_right, kModel_wall_straight_door_double_right_both_extends,
            kModel_wall_straight_door_double_right_right_extends, kModel_wall_straight_door_double_right_left_extends,
            kModel_wall_straight_door_double_right_right_cap, kModel_wall_straight_door_double_right_left_cap,
            kModel_wall_straight_door_double_right_bothcap, kModel_wall_straight_door_double_right_right_extends_cap,
            kModel_wall_straight_door_double_right_left_extends_cap },
          ePortalNone },
    },
    {
        { { kModel_wall_window_fullheight, kModel_wall_window_fullheight_both_extends,
            kModel_wall_window_fullheight_right_extends, kModel_wall_window_fullheight_left_extends,
            kModel_wall_window_fullheight_right_cap, kModel_wall_window_fullheight_left_cap,
            kModel_wall_window_fullheight_bothcap, kModel_wall_window_fullheight_right_extends_cap,
            kModel_wall_window_fullheight_left_extends_cap },
          ePortalFullLength },
        { { kModel_wall_window_largepunched, kModel_wall_window_largepunched_both_extends,
            kModel_wall_window_largepunched_right_extends, kModel_wall_window_largepunched_left_extends,
            kModel_wall_window_largepunched_right_cap, kModel_wall_window_largepunched_left_cap,
            kModel_wall_window_largepunched_bothcap, kModel_wall_window_largepunched_right_extends_cap,
            kModel_wall_window_largepunched_left_extends_cap },
          ePortalFullLength },
        { { kModel_wall_window_halfheight, kModel_wall_window_halfheight_both_extends,
            kModel_wall_window_halfheight_right_extends, kModel_wall_window_halfheight_left_extends,
            kModel_wall_window_halfheight_right_cap, kModel_wall_window_halfheight_left_cap,
            kModel_wall_window_halfheight_bothcap, kModel_wall_window_halfheight_right_extends_cap,
            kModel_wall_window_halfheight_left_extends_cap },
          ePortalStandardWindow },
        { { kModel_wall_window_smallpunched, kModel_wall_window_smallpunched_both_extends,
            kModel_wall_window_smallpunched_right_extends, kModel_wall_window_smallpunched_left_extends,
            kModel_wall_window_smallpunched_right_cap, kModel_wall_window_smallpunched_left_cap,
            kModel_wall_window_smallpunched_bothcap, kModel_wall_window_smallpunched_right_extends_cap,
            kModel_wall_window_smallpunched_left_extends_cap },
          ePortalSmallHigh },
        { { kModel_wall_window_storefrontleft, kModel_wall_window_storefrontleft_both_extends,
            kModel_wall_window_storefrontleft_right_extends, kModel_wall_window_storefrontleft_left_extends,
            kModel_wall_window_storefrontleft_right_cap, kModel_wall_window_storefrontleft_left_cap,
            kModel_wall_window_storefrontleft_bothcap, kModel_wall_window_storefrontleft_right_extends_cap,
            kModel_wall_window_storefrontleft_left_extends_cap },
          ePortalFullLength },
        { { kModel_wall_window_storefrontmiddle, kModel_wall_window_storefrontmiddle_both_extends,
            kModel_wall_window_storefrontmiddle_right_extends, kModel_wall_window_storefrontmiddle_left_extends,
            kModel_wall_window_storefrontmiddle_right_cap, kModel_wall_window_storefrontmiddle_left_cap,
            kModel_wall_window_storefrontmiddle_bothcap, kModel_wall_window_storefrontmiddle_right_extends_cap,
            kModel_wall_window_storefrontmiddle_left_extends_cap },
          ePortalFullLength },
        { { kModel_wall_window_storefrontright, kModel_wall_window_storefrontright_both_extends,
            kModel_wall_window_storefrontright_right_extends, kModel_wall_window_storefrontright_left_extends,
            kModel_wall_window_storefrontright_right_cap, kModel_wall_window_storefrontright_left_cap,
            kModel_wall_window_storefrontright_bothcap, kModel_wall_window_storefrontright_right_extends_cap,
            kModel_wall_window_storefrontright_left_extends_cap },
          ePortalFullLength },
        { { kModel_wall_window_peekholefancy, kModel_wall_window_peekholefancy_both_extends,
            kModel_wall_window_peekholefancy_right_extends, kModel_wall_window_peekholefancy_left_extends,
            kModel_wall_window_peekholefancy_right_cap, kModel_wall_window_peekholefancy_left_cap,
            kModel_wall_window_peekholefancy_bothcap, kModel_wall_window_peekholefancy_right_extends_cap,
            kModel_wall_window_peekholefancy_left_extends_cap },
          ePortalSmallHigh },
        { { kModel_wall_window_alien, kModel_wall_window_alien_both_extends, kModel_wall_window_alien_right_extends,
            kModel_wall_window_alien_left_extends, kModel_wall_window_alien_right_cap,
            kModel_wall_window_alien_left_cap, kModel_wall_window_alien_bothcap,
            kModel_wall_window_alien_right_extends_cap, kModel_wall_window_alien_left_extends_cap },
          ePortalFullLength },
        { { kModel_wall_window_fancy, kModel_wall_window_fancy_both_extends, kModel_wall_window_fancy_right_extends,
            kModel_wall_window_fancy_left_extends, kModel_wall_window_fancy_right_cap,
            kModel_wall_window_fancy_left_cap, kModel_wall_window_fancy_bothcap,
            kModel_wall_window_fancy_right_extends_cap, kModel_wall_window_fancy_left_extends_cap },
          ePortalFullLength },
    },
};

DiagWallTable g_diagWallTable = {
    { kModel_wall_diagonal, kModel_wall_diagonal_both_extends, kModel_wall_diagonal_right_extends,
      kModel_wall_diagonal_left_extends, kModel_wall_diagonal_right_cap, kModel_wall_diagonal_left_cap,
      kModel_wall_diagonal_bothcap, kModel_wall_diagonal_right_extends_cap, kModel_wall_diagonal_left_extends_cap }
};

int RemapWallId(TileWallsSegment id)
{
    for (int i = 0; i < kNumTileWallsSegments; i++)
    {
        if (s_wallConfigIdMap[i] == id)
        {
            return i;
        }
    }
    return -1;
}

unsigned int RemapWallpaperId(unsigned int)
{
    const WallSet& tiles = _globals.GetWallSet();
    return tiles[0]->shaderID;
}

unsigned int RemapFloorId(unsigned int id)
{
    const FloorSet& tiles = _globals.GetFloorSet();
    if (id >= tiles.size())
    {
        id = 0;
    }
    return tiles[id]->shaderID;
}

unsigned int RemapWallShadowId(unsigned int id)
{
    for (int j = 0; j < WallTable::kNumDoors; j++)
    {
        for (int i = 0; i < NUM_WALL_VARIANTS; i++)
        {
            if (g_wallTable.door[j].wall[i] == id)
            {
                return g_wallTable.standard.wall[i];
            }
        }
    }

    for (int j = 0; j < WallTable::kNumWindows; j++)
    {
        for (int i = 0; i < NUM_WALL_VARIANTS; i++)
        {
            if (g_wallTable.window[j].wall[i] == id)
            {
                return g_wallTable.standard.wall[i];
            }
        }
    }

    return id;
}
