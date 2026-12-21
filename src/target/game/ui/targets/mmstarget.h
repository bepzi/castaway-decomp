#ifndef TARGET_GAME_UI_TARGETS_MMSTARGET_H
#define TARGET_GAME_UI_TARGETS_MMSTARGET_H

#include "target/game/ui/targets/houseselectmap.h"
#include "target/game/ui/core/uibase.h"

class CHouseSelectMap;
class ERC;

class MMSTarget : public UIObjectBase
{
public:
    virtual ~MMSTarget();
    virtual void Update();
    virtual void Draw(ERC* prc);
    MMSTarget();
    void PauseSlideshow();
    void UnpauseSlideshow();

private:
    CHouseSelectMap* m_BackgroundLot;
};

#endif
