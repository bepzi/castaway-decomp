#include "common/base/core/e_visinfodecomp.h"

void EVisInfoDecomp::Init(EBitArray* data, int startDataPos)
{
    m_pData = data;
    m_startDataPos = startDataPos;
}

bool EVisInfoDecomp::GetFrame(float frame) { return m_pData->GetBit(m_startDataPos + (int)frame); }
