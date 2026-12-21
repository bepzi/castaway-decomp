#include "common/base/core/e_syncobject.h"

ESyncObject::ESyncObject() {}

ESyncObject::~ESyncObject() {}

bool ESyncObject::Release(unsigned int, unsigned int*) { return Release(); }
