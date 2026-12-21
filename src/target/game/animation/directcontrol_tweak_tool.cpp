#include "target/game/animation/directcontrol_tweak_tool.h"
#include "target/game/animation/directcontrol_tweak_tool.h"
#include "common/base/e_standard_macros.h"
DirectControlTweakTool::~DirectControlTweakTool() {}

const float DirectControlTweakTool::kFreeMoveRunVelocity = 60.8f;
const float DirectControlTweakTool::kFreeMoveWalkVelocity = 28.8f;
const float DirectControlTweakTool::kFreeMoveStandingTurnRate = 3.0f * PI;
const float DirectControlTweakTool::kFreeMoveMovingTurnRate = 3.0f * PI;
const float DirectControlTweakTool::kRoutingSidestepVelocity = 24.0f;
const float DirectControlTweakTool::kSidestepStartMotionTrackPos = 0.25f;
const float DirectControlTweakTool::kSidestepStopMotionTrackPos = 0.7f;
const float DirectControlTweakTool::kCameraZoomVelocityFactor = 0.5f;
const float DirectControlTweakTool::s_simRadius = 0.24f;
