#include "target/game/ui/targets/mmstarget.h"
#include "target/game/ui/targets/houseselectmap.h"

#include "target/game/ui/core/uibase.h"
#include "common/base/e_standard_macros.h"

MMSTarget::MMSTarget() : m_BackgroundLot(NULL)
{
    UI_OBJECT_BASE_INIT(MMSTarget, "MMSTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallDraw(UIDrawTable::eHighPriority);
    m_BackgroundLot = new CHouseSelectMap;
}

MMSTarget::~MMSTarget()
{
    SAFE_DELETE(m_BackgroundLot);
    UIObjectBaseClean();
}

void MMSTarget::Update() { m_BackgroundLot->Update(); }

void MMSTarget::Draw(ERC* prc) { m_BackgroundLot->Draw(prc); }

void MMSTarget::PauseSlideshow()
{
    if (m_BackgroundLot)
    {
        m_BackgroundLot->PauseSlideshow();
    }
}

void MMSTarget::UnpauseSlideshow()
{
    if (m_BackgroundLot)
    {
        m_BackgroundLot->UnpauseSlideshow();
    }
}
