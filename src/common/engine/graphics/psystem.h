#ifndef COMMON_ENGINE_GRAPHICS_PSYSTEM_H
#define COMMON_ENGINE_GRAPHICS_PSYSTEM_H

class E3DWindow;
class EMat4;
class ERC;
class PVector4;
struct particle;
struct pemitter;
struct pemitterinfo;
struct psystem;

extern "C" int PEmitterCreate(pemitter** ppEmitter, const char* sName, pemitterinfo* pInfo);
extern "C" int PEmitterCreateLoc(pemitter** ppEmitter, psystem* pPSystem, pemitterinfo* pInfo, const PVector4& vPos);
extern "C" void PEmitterSetMatrix(pemitter* pEmitter, const EMat4& mat);
extern "C" void PEmitterCalcBounds(pemitter* pEmitter);
extern "C" void PEmitterCull(pemitter* pEmitter, E3DWindow* pWin);
extern "C" particle* PEmitterCreateParticle(pemitter* pEmitter, const PVector4& vPos, const PVector4& vVel);
extern "C" void PEmitterEmitParticles(pemitter* pEmitter, float fTDelta);
extern "C" void PEmitterDrawParticles(ERC* prc, const pemitter* pEmitter);
extern "C" void PEmitterReset(pemitter* pEmitter);
extern "C" void PEmitterDestroy(pemitter** pEmit);
extern "C" void PEmitterDeferDestroy(pemitter* pEmitter, int nTimer);
extern "C" int PEmitterReg(psystem* pPSystem, pemitter* pEmitter);
extern "C" void PEmitterUnReg(psystem* pPSystem, pemitter* pEmitter);
extern "C" int PEmitterGetNumParticles(pemitter* pEmitter);
extern "C" void PEmitterSubmitParticles(pemitter* pEmitter, float fTDelta);
extern "C" int PSystemStartup(int nSystems, int nEmitters, int nParticles);
extern "C" int PSystemShutdown();
extern "C" int PSystemCreateGlobals();
extern "C" void PSystemIsEmpty(psystem* pPSystem);
extern "C" void PSystemClean(psystem* pPSystem);
extern "C" int PSystemCreate(psystem** pPSystem, const char* sName);
extern "C" void PSystemDestroy(psystem** pSys);
extern psystem* g_pParticleSystem;
extern psystem* g_pParticleWeatherSystem;
extern psystem* g_pParticleModelSystem;
extern psystem* g_pParticleTransSystem;

#endif
