#include "target/game/wrapper/textblock.cpp"
#include "target/game/wrapper/wrapper.cpp"
#include "target/external/aptxmlimpl/source/AptXmlImpl/dirtyxml.cpp"
#include "target/external/aptxmlimpl/source/AptXmlImpl/xmlparse.cpp"
#if defined(EA_PLATFORM_PS2)
#include "target/game/ps2/objimagemaker.cpp"
#endif
#include "target/game/ngc/ctgfile_ngc.cpp"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/ngc/ctgmicrotimer_ngc.cpp"
#elif defined(EA_PLATFORM_PS2)
#include "target/game/ps2/ctgmicrotimer_ps2.cpp"
#else
#error "The timer functions of ctgmicrotimer.h are not defined for this platform"
#endif
