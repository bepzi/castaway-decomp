#ifndef PS2_STDDEF_H
#define PS2_STDDEF_H

#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void*)0)
#endif
#endif

#define offsetof(ST, M) ((size_t) & (((ST*)0)->M))

// `long` is 64 bits.
typedef int intptr_t;
typedef unsigned int uintptr_t;
typedef int ptrdiff_t;
typedef unsigned int size_t;

// For EABase, which defines them where <stddef.h> does not.
#define _INTPTR_T_DEFINED
#define _UINTPTR_T_DEFINED

#endif
