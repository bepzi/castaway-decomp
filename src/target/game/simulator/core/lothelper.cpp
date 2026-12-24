#include "target/game/simulator/core/lothelper.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/resource/e_rdataset.h"
#include "target/game/simulator/core/recon.h"

const float LotHelper::m_PulseSecondsMin = 1.0f;

LotHelper::LotHelper()
    : m_CurrentLot(0)
    , m_AdjacentLotsMask(0)
    , m_CurrentResourceID(0)
    , m_CurrentResourceName(NULL)
    , m_CurrentResourceIndex(0)
    , m_CurrentLotMaskIndex(0)
    , m_CurrentStage(kStageAddRef)
{
    ResetClock();
    ResetResFiles();
}

void LotHelper::ResetFlagsForLot(int lotNum)
{
    for (int i = 0; i < m_pNumResFileObjects; i++)
    {
        m_pResFileDatasetLotFlags[i] &= ~(1 << (lotNum - 1));
    }
}

void LotHelper::FlagDatasetForLot(unsigned int id, int lotNum, bool shouldLoad)
{
    unsigned int index = findResFileObjectIndex(id);
    if (shouldLoad)
    {
        m_pResFileDatasetLotFlags[index] |= 1 << (lotNum - 1);
    }
    else
    {
        m_pResFileDatasetLotFlags[index] &= ~(1 << (lotNum - 1));
    }
}

void LotHelper::ResetResFiles()
{
    m_pNumResFileObjects = 0;
    m_numQueuedResFileAdds = 0;
    for (int i = 0; i < kMaxDatasets; i++)
    {
        m_pResFileDatasetIds[i] = 0;
        m_pResFileDatasetLotFlags[i] = 0;
    }
}

void LotHelper::FinalizeQueuedResFileAdds()
{
    if (m_numQueuedResFileAdds <= 0)
    {
        return;
    }

    int iNext;
    int iSorted;

    m_pNumResFileObjects += m_numQueuedResFileAdds;
    int numResfileObjects = m_pNumResFileObjects;
    for (iSorted = 1; iSorted < numResfileObjects; iSorted++)
    {
        unsigned int tempDsId = m_pResFileDatasetIds[iSorted];
        unsigned int tempLotFlags = m_pResFileDatasetLotFlags[iSorted];

        iNext = iSorted;
        int iCurrent = iSorted - 1;
        while (iNext > 0 && tempDsId < m_pResFileDatasetIds[iCurrent])
        {
            m_pResFileDatasetIds[iNext] = m_pResFileDatasetIds[iCurrent];
            m_pResFileDatasetLotFlags[iNext] = m_pResFileDatasetLotFlags[iCurrent];
            iNext--;
            iCurrent--;
        }

        m_pResFileDatasetIds[iNext] = tempDsId;
        m_pResFileDatasetLotFlags[iNext] = tempLotFlags;
    }

    m_numQueuedResFileAdds = 0;
}

void LotHelper::AddRefObjectsInLot(int lotNum)
{
    for (int i = 0; i < kMaxDatasets; i++)
    {
        if (m_pResFileDatasetLotFlags[i] & (1 << (lotNum - 1)))
        {
            _datasetman.AddRefAsync(m_pResFileDatasetIds[i]);
        }
    }
}

void LotHelper::DelRefObjectsInLot(int lotNum)
{
    for (int i = 0; i < kMaxDatasets; i++)
    {
        if (m_pResFileDatasetLotFlags[i] & (1 << (lotNum - 1)))
        {
            _datasetman.DelRef(m_pResFileDatasetIds[i], EResourceManager::ENABLE_CACHING);
        }
    }
}

unsigned int LotHelper::findResFileObjectIndex(unsigned int id)
{
    int start = 0;
    int end = m_pNumResFileObjects - 1;

    while (start <= end)
    {
        int current = (end - start) / 2 + start;
        if (m_pResFileDatasetIds[current] == id)
        {
            return current;
        }

        if (m_pResFileDatasetIds[current] < id)
        {
            start = current + 1;
        }
        else
        {
            end = current - 1;
        }
    }

    for (int i = 0; i < m_numQueuedResFileAdds; i++)
    {
        if (m_pResFileDatasetIds[i + m_pNumResFileObjects] == id)
        {
            return i + m_pNumResFileObjects;
        }
    }

    m_pResFileDatasetIds[m_pNumResFileObjects + m_numQueuedResFileAdds] = id;
    m_pResFileDatasetLotFlags[m_pNumResFileObjects + m_numQueuedResFileAdds] = 0;
    m_numQueuedResFileAdds++;
    return m_pNumResFileObjects + m_numQueuedResFileAdds - 1;
}

void LotHelper::DoStream(ReconBuffer* r, int)
{
    if (r->IsReading())
    {
        ResetResFiles();
    }
    else
    {
        FinalizeQueuedResFileAdds();
    }

    r->Recon16(&m_pNumResFileObjects, 1);
    for (int i = 0; i < m_pNumResFileObjects; i++)
    {
        r->Recon32((int*)&m_pResFileDatasetIds[i], 1);
        r->Recon32((int*)&m_pResFileDatasetLotFlags[i], 1);
    }
}
