#ifndef COMMON_ENGINE_CORE_BACKGROUNDCMD_H
#define COMMON_ENGINE_CORE_BACKGROUNDCMD_H

enum BackCommand
{
    kBackCmdFlush = 1,
    kBackCmdTerminate = 2,
    kBackCmdExecRoutine = 3,
    kBackCmdExecArgRoutine = 4,

    kBackMAX
};

class EEvent;

class BackgroundCmd
{
public:
    BackgroundCmd() { m_pArg = NULL; }

    BackCommand m_cmd;

    union
    {
        void (*m_pRoutine)();
        void (*m_pArgRoutine)(void*);
        EEvent* m_pFlushEvent;
    };

    bool m_bWait;
    void* m_pArg;
};

#endif
