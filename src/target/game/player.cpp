#include "target/game/player.h"
#include "common/base/core/e_vec3.h"
#include "target/game/flashpimenu.h"
#include "target/game/camera.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/person.h"

static EVec3 s_plumbBobLightDir(0.5773f, 0.5773f, -0.5773f);
static EVec3 s_plumbBobAmbientColor(0.4f, 0.4f, 0.6f);
static EVec3 s_interactorColor(1.0f, 1.0f, 3.0f);

Player::Player() : m_neighbor(NULL), m_pPiMenu(NULL) {}

void Player::Reset(int)
{
    if (!m_pPiMenu)
    {
        m_pPiMenu = new FlashPiMenu;
    }
    if (!m_pCamera)
    {
        m_pCamera = new ESimsCam;
    }

    if (m_pCamera)
    {
        m_pCamera->Init();
    }
}

EVec3& Player::GetInteractorColor() const { return s_interactorColor; }

Neighbor* Player::GetPrimaryNeighbor()
{
    Neighborhood* pNeighborhood = GetNeighborhood();
    Family* pFamily = pNeighborhood->GetFamily(_gd.GetSelectedFamily());
    Neighbor* pNeighbor = NULL;
    if (pFamily)
    {
        for (int i = 0; i < (int)GetNghResFile()->GetNumSimsPerFamily(); i++)
        {
            const FamilyMember* pFamilyMember = pFamily->GetIndexedMember(i);
            if (pFamilyMember)
            {
                pNeighbor = pNeighborhood->FindNeighborByGUID(pFamilyMember->GetGUID());
                break;
            }
        }
    }

    m_neighbor = pNeighbor;
    return pNeighbor;
}

Neighbor* Player::GetSelectedNeighbor()
{
    cXPerson* pPerson = _globals.GetSelectedPerson();
    if (pPerson)
    {
        return GetNeighborhood()->FindNeighborByID(pPerson->GetNeighborID());
    }
    return NULL;
}
