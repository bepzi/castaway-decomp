#ifndef COMMON_BASE_PS2_E_PS2MEMORY_H
#define COMMON_BASE_PS2_E_PS2MEMORY_H

static const int kQuadwordShift = 4;
static const int kQuadwordSize = 1 << kQuadwordShift;
static const int kWordsPerQuadword = 4;

static const unsigned int kPhysicalAddressMask = 0x0fffffff;
static const unsigned int kUncached = 0x20000000;
static const unsigned int kUncachedAccelerated = 0x30000000;
static const unsigned int kUncachedMask = 0x70000000;
static const unsigned int kScratchpad = 0x70000000;

#endif
