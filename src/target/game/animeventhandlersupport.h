#ifndef TARGET_GAME_ANIMEVENTHANDLERSUPPORT_H
#define TARGET_GAME_ANIMEVENTHANDLERSUPPORT_H

struct EAnimNote;
class FrameEffectsManager;

void HandleBloomEvent(const EAnimNote& event, FrameEffectsManager* feManager);
void HandleMotionBlurEvent(const EAnimNote& event, FrameEffectsManager* feManager);
void HandleDepthOfFieldEvent(const EAnimNote& event, FrameEffectsManager* feManager);

#endif
