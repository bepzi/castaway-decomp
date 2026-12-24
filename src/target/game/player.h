#ifndef TARGET_GAME_PLAYER_H
#define TARGET_GAME_PLAYER_H

#include "target/game/simulator/core/neighbor.h"

class ESimsCam;
class EVec3;
class FlashPiMenu;

class Player
{
public:
    FlashPiMenu* GetPiMenu() { return m_pPiMenu; }
    ESimsCam* GetCamera() { return m_pCamera; }
    Player();
    void Reset(int);
    EVec3& GetInteractorColor() const;
    Neighbor* GetPrimaryNeighbor();
    Neighbor* GetSelectedNeighbor();

private:
    Neighbor* m_neighbor;
    FlashPiMenu* m_pPiMenu;
    ESimsCam* m_pCamera;
};

#endif
