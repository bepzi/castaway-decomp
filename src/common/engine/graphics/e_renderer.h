#ifndef COMMON_ENGINE_GRAPHICS_E_RENDERER_H
#define COMMON_ENGINE_GRAPHICS_E_RENDERER_H

#include "common/base/core/e_thread.h"

class ERenderer;
class ETexture;

class ERenderer : public EThread
{
public:
    virtual ~ERenderer();
    virtual ETexture* GetCurrentTexture(int) { return NULL; }
    virtual int GetNumberOfFullScenePasses() { return 1; }
    virtual void BeginFullScenePass(int) {}
    virtual void EndFullScenePass(int) {}
    ERenderer();
};

extern ERenderer* _pRend;
#if defined(EA_PLATFORM_PS2)
extern int _numVertices;
#endif

inline ERenderer* GetCurrentRenderer() { return _pRend; }

#endif
