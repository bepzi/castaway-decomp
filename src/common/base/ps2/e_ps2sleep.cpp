#include "common/base/ps2/e_ps2sleep.h"
#include <eekernel.h>

ESleep::ESleep() {}

ESleep::~ESleep() {}

void ESleep::Sleep(unsigned int ms) { DelayThread(ms * 1000); }
