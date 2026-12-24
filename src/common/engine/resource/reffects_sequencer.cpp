#include "common/engine/resource/reffects_sequencer.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_dataheader.h"

E_IMPLEMENT_TYPE(REffectsSequencer, 1);
E_IMPLEMENT_TYPE_STREAMING(REffectsSequencer)

REffectsSequencer::REffectsSequencer() {}

REffectsSequencer::~REffectsSequencer() { Deallocate(); }

void REffectsSequencer::Deallocate() { DelRefSubResources(); }

void REffectsSequencer::DelRefSubResources() {}

void REffectsSequencer::AddRefSubResources() {}

bool REffectsSequencer::TryIncrementSubResources() { return true; }

static const int kSequencerVersion = 1;

#pragma auto_inline off
void REffectsSequencer::Load(EFile* binaryFile)
{
    DelRefSubResources();
    if (!binaryFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*binaryFile, 'ESEQ', kSequencerVersion, kSequencerVersion))
    {
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    AddRefSubResources();
}
#pragma auto_inline reset

void REffectsSequencer::Refresh(EFile* pFile)
{
    if (pFile)
    {
        DelRefSubResources();
        Load(pFile);
    }
}
