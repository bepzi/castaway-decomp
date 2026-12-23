#include "common/engine/effects/effect.cpp"
#include "common/engine/effects/effectsfunctions.cpp"
#include "common/engine/effects/effectsmath.cpp"
#include "common/engine/effects/frameeffects.cpp"
#include "common/engine/effects/frameeffectsmanager.cpp"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/effects/ngc/frameeffectsngc.cpp"
#elif defined(EA_PLATFORM_PS2)
#include "common/engine/effects/ps2/fastparticleemitterps2.cpp"
#include "common/engine/effects/ps2/frameeffectsps2.cpp"
#endif
