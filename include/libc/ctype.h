#ifndef MSL_CTYPE_H
#define MSL_CTYPE_H
#include <locale.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define ctype_digit 0x0008
#define ctype_lower 0x0020
#define ctype_xdigit 0x0400

int isalnum(int c);

inline int isdigit(int c) {
    return (c < 0 || c >= 256) ? 0 : (int)((&_current_locale)->ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_digit);
}
static inline int islower(int c) {
    return (c < 0 || c >= 256) ? 0 : (int)((&_current_locale)->ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_lower);
}

#if defined(__MWERKS__) && __option(dont_inline)
int isxdigit(int c);
int tolower(int x);
int toupper(int x);
#else
static inline int isxdigit(int c) {
    return (c < 0 || c >= 256) ? 0 : (int)((&_current_locale)->ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_xdigit);
}
static inline int toupper(int x) {
    return (x < 0 || x >= 256)
               ? x
               : (int)(&_current_locale)->ctype_cmpt_ptr->upper_map_ptr[x];
}
static inline int tolower(int x) {
    return (x < 0 || x >= 256)
               ? x
               : (int)(&_current_locale)->ctype_cmpt_ptr->lower_map_ptr[x];
}
#endif

#ifdef __cplusplus
}
#endif
#endif
