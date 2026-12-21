#ifndef COMMON_ENGINE_CORE_BACKGROUND_H
#define COMMON_ENGINE_CORE_BACKGROUND_H

class Background
{
public:
    Background() {}
    virtual ~Background();
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void TerminateThread() = 0;
    virtual bool IsCallingThread() = 0;
    virtual void Update() = 0;
    virtual void Flush() = 0;
    virtual void ExecuteRoutine(void (*)(void)) = 0;
    virtual void ExecuteArgRoutine(void (*)(void*), void* data) = 0;
};

extern Background* _pBackground;

#endif
