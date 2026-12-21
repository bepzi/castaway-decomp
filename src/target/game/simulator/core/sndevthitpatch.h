#ifndef TARGET_GAME_SIMULATOR_CORE_SNDEVTHITPATCH_H
#define TARGET_GAME_SIMULATOR_CORE_SNDEVTHITPATCH_H


struct SndEvtHitPatch
{
    SndEvtHitPatch()
    {
        m_musicID = 0;
        m_sampleID = 0;
    }

    unsigned int m_musicID;
    unsigned int m_sampleID;
};

#endif
