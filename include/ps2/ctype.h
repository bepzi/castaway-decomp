#ifndef PS2_CTYPE_H
#define PS2_CTYPE_H

#ifdef __cplusplus
extern "C" {
#endif

#define _U 0x01
#define _L 0x02
#define _N 0x04
#define _S 0x08
#define _P 0x10
#define _X 0x40

extern const char _ctype_[];

#define isascii(c) ((unsigned int)(c) <= 0x7F)

#ifdef __cplusplus
}
#endif

static inline int isupper(int c) { return (_ctype_ + 1)[c] & _U; }
static inline int islower(int c) { return (_ctype_ + 1)[c] & _L; }
static inline int isdigit(int c) { return (_ctype_ + 1)[c] & _N; }
static inline int isxdigit(int c) { return (_ctype_ + 1)[c] & (_X | _N); }
static inline int isspace(int c) { return (_ctype_ + 1)[c] & _S; }
static inline int isalnum(int c) { return (_ctype_ + 1)[c] & (_U | _L | _N); }
static inline int isgraph(int c) { return (_ctype_ + 1)[c] & (_P | _U | _L | _N); }
static inline int tolower(int c) { return isupper(c) ? c - 'A' + 'a' : c; }
static inline int toupper(int c) { return islower(c) ? c - 'a' + 'A' : c; }

#endif
