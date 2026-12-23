#ifndef COMMON_ENGINE_GRAPHICS_PSYSTEM_H
#define COMMON_ENGINE_GRAPHICS_PSYSTEM_H

struct pemitter;
struct psystem;

extern "C" void PEmitterReset(pemitter* pEmitter);
extern "C" void PEmitterDestroy(pemitter** pEmit);
extern "C" void PEmitterUnReg(psystem* pPSystem, pemitter* pEmitter);
extern "C" void PEmitterSubmitParticles(pemitter* pEmitter, float fTDelta);
extern "C" void PSystemIsEmpty(psystem* pPSystem);
extern "C" void PSystemClean(psystem* pPSystem);
extern "C" int PSystemCreate(psystem** pPSystem, const char* sName);
extern "C" void PSystemDestroy(psystem** pSys);
extern psystem* g_pParticleSystem;
extern psystem* g_pParticleWeatherSystem;
extern psystem* g_pParticleModelSystem;

#endif
