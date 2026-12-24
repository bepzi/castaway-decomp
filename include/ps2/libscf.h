#ifndef PS2_LIBSCF_H
#define PS2_LIBSCF_H

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_JAPANESE_LANGUAGE 0
#define SCE_ENGLISH_LANGUAGE 1
#define SCE_FRENCH_LANGUAGE 2
#define SCE_SPANISH_LANGUAGE 3
#define SCE_GERMAN_LANGUAGE 4
#define SCE_ITALIAN_LANGUAGE 5
#define SCE_DUTCH_LANGUAGE 6
#define SCE_PORTUGUESE_LANGUAGE 7

int sceScfGetLanguage(void);

#ifdef __cplusplus
}
#endif

#endif
