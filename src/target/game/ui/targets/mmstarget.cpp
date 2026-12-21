#include "target/game/ui/targets/mmstarget.h"
#include "target/game/ui/targets/houseselectmap.h"

#include "target/game/ui/core/uibase.h"
#include "common/base/e_standard_macros.h"

MMSTarget::MMSTarget() : m_BackgroundLot(NULL)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &MMSTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &MMSTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &MMSTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &MMSTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &MMSTarget::Draw);
    m_className = "MMSTarget";
    UIObjectBaseInit();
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
