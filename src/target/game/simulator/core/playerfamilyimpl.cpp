#include "target/game/simulator/core/playerfamilyimpl.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/nghresfile.h"

PlayerFamilyImpl::PlayerFamilyImpl(int number) : FamilyImpl(number) {}

PlayerFamilyImpl::PlayerFamilyImpl(FamilyImpl* inFam) : FamilyImpl(inFam) {}

PlayerFamilyImpl::~PlayerFamilyImpl() {}

void PlayerFamilyImpl::ClearFamily()
{
    FamilyImpl::ClearFamily();
    memset(m_stats, 0, sizeof(m_stats));
}

void PlayerFamilyImpl::DoStream(ReconBuffer* rb, int version)
{
    FamilyImpl::DoStream(rb, version);
    if (fNumber >= 1)
    {
        E_ASSERT(NghResFile::GetNumModifiableFamilies());
    }
    rb->Recon16(m_stats, kNumStats);
}

signed short PlayerFamilyImpl::GetStatValue(int stat) const
{
    if (stat < 0 || stat >= kNumStats)
    {
        return 0;
    }
    return m_stats[stat];
}

bool PlayerFamilyImpl::GetStatRef(int stat, const short** ref)
{
    if (!ref)
    {
        return false;
    }
    if (stat < 0 || stat >= kNumStats)
    {
        *ref = NULL;
        return false;
    }

    *ref = &m_stats[stat];
    return true;
}

bool PlayerFamilyImpl::SetStatValue(int stat, short value)
{
    if (stat < 0 || stat >= kNumStats)
    {
        return false;
    }
    m_stats[stat] = value;
    return true;
}
