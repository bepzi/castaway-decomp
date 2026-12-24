#include "common/base/core/e_vec3.h"
#include "target/game/animation/awareness_tweak_tool.h"
#include "common/base/e_standard_macros.h"

const float AwarenessTweakTool::kAwarenessAngleTurnRate = PI;
const float AwarenessTweakTool::kAwarenessLookupDelay = 5.0f;
const float AwarenessTweakTool::kInfluenceTileDistance = 15.0f;
const float AwarenessTweakTool::kAwarenessMaxAllowableAngle = 110.0f * 0.0174532925f;
const float AwarenessTweakTool::kAwarenessMaxAllowablePetAngle = 110.0f * 0.0174532925f;
const float AwarenessTweakTool::kAwarenessMaxAllowableLookupAngle = 50.0f * 0.0174532925f;
const float AwarenessTweakTool::kAwarenessMaxAllowablePetLookupAngle = 50.0f * 0.0174532925f;
const float AwarenessTweakTool::kMaxLookupAngle = 0.6f;
const float AwarenessTweakTool::kTimeBetweenHungerAnims = 3.0f;
const float AwarenessTweakTool::kTotalAngleTurn = 180.0f;

EVec3 AwarenessTweakTool::kMaxHeadNodeAwarenessAngle() { return EVec3(0.6f, 0.0f, 70.0f * 0.0174532925f); }

EVec3 AwarenessTweakTool::kMaxTorsoNodeAwarenessAngle() { return EVec3(0.0f, 0.0f, 50.0f * 0.0174532925f); }

EVec3 AwarenessTweakTool::kMaxPetHeadNodeAwarenessAngle() { return EVec3(0.6f, 0.0f, 70.0f * 0.0174532925f); }

AwarenessTweakTool::AwarenessTweakTool() {}

AwarenessTweakTool::~AwarenessTweakTool() {}
