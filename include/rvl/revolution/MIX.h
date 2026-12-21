#ifndef RVL_SDK_MIX_H
#define RVL_SDK_MIX_H
#include <revolution/AX.h>
#ifdef __cplusplus
extern "C" {
#endif

#define MIX_SOUND_MODE_MONO 0
#define MIX_SOUND_MODE_DPL2 3

void MIXInit(void);
void MIXQuit(void);
void MIXSetSoundMode(u32 mode);
void MIXUpdateSettings(void);
void MIXInitChannel(AXVPB* p, u32 mode, int input, int auxA, int auxB, int auxC, int pan, int span, int fader);
void MIXReleaseChannel(AXVPB* p);
void MIXSetInput(AXVPB* p, int dB);
void MIXSetFader(AXVPB* p, int dB);
void MIXSetPan(AXVPB* p, int pan);
void MIXMute(AXVPB* p);
void MIXUnMute(AXVPB* p);

#ifdef __cplusplus
}
#endif
#endif
