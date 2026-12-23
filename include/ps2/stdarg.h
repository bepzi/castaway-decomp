#ifndef PS2_STDARG_H
#define PS2_STDARG_H

typedef char* va_list;

// Every argument takes a multiple of 8 bytes, the size of a register.
#define __va_reg_size 8
#define __va_size(TYPE) ((sizeof(TYPE) + __va_reg_size - 1) & ~(__va_reg_size - 1))

#define __va_num_regs 8
#define __va_num_named_regs __builtin_args_info(2)
#define __va_first(LAST) \
    ((char*)__builtin_next_arg(LAST) - \
     (__va_num_named_regs < __va_num_regs ? (__va_num_regs - __va_num_named_regs) * __va_reg_size : 0))

#define va_start(AP, LAST) ((AP) = __va_first(LAST))
#define va_arg(AP, TYPE) (*(TYPE*)(((AP) += __va_size(TYPE)) - __va_size(TYPE)))
#define va_end(AP) ((void)0)

#endif
