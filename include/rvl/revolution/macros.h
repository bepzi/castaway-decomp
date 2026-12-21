#ifndef MACROS_H
#define MACROS_H

#define ROUND_UP(x, align) (((x) + (align)-1) & (-(align)))

// The line a statement has in the original file, where the line itself is compiled in (an assertion, an
// allocation). The matching build needs the original's number; any other build reports its own.
#ifdef FORCE_WII_MATCH
#define SOURCE_LINE(line) (line)
#else
#define SOURCE_LINE(line) __LINE__
#endif

#define DECL_WEAK __declspec(weak)

// For VSCode
#ifdef __INTELLISENSE__
#define asm
#define __attribute__(x)
#define __declspec(x)
#endif

#endif
