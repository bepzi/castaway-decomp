#ifndef TARGET_GAME_SIMULATOR_CORE_LOTHELPER_H
#define TARGET_GAME_SIMULATOR_CORE_LOTHELPER_H

class ReconBuffer;

enum ResourceStage
{
    kStageAddRef = 0,
    kStageDelRef = 1
};

class LotHelper
{
public:
    static const int kMaxDatasets = 1024;

public:
    LotHelper();
    void ResetFlagsForLot(int lotNum);
    void FlagDatasetForLot(unsigned int id, int lotNum, bool shouldLoad);
    void ResetResFiles();
    void FinalizeQueuedResFileAdds();
    void AddRefObjectsInLot(int lotNum);
    void DelRefObjectsInLot(int lotNum);
    unsigned int findResFileObjectIndex(unsigned int id);
    void DoStream(ReconBuffer* r, int);
    void ResetClock() { m_PulseClock = 0.0f; }

private:
    signed short m_pNumResFileObjects;
    unsigned int m_pResFileDatasetIds[kMaxDatasets];
    unsigned int m_pResFileDatasetLotFlags[kMaxDatasets];
    signed short m_numQueuedResFileAdds;
    int m_CurrentLot;
    unsigned int m_AdjacentLotsMask;
    unsigned int m_CurrentResourceID;
    char* m_CurrentResourceName;
    int m_CurrentResourceIndex;
    int m_CurrentLotMaskIndex;
    ResourceStage m_CurrentStage;
    char m_HousePreDataset[64];
    float m_PulseClock;

    static const float m_PulseSecondsMin;
};

#endif
