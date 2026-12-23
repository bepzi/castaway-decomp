#ifndef PS2_STDARG_H
#define PS2_STDARG_H

typedef char* va_list;

// Every argument takes a multiple of 8 bytes, the size of a register.
#define __va_size(TYPE) ((sizeof(TYPE) + 7) & ~7)

#define va_start(AP, LAST) ((AP) = (char*)__builtin_next_arg(LAST))
#define va_arg(AP, TYPE) (*(TYPE*)(((AP) += __va_size(TYPE)) - __va_size(TYPE)))
#define va_end(AP) ((void)0)

#endif
