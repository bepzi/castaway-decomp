#ifndef TARGET_GAME_UI_CORE_PLATFORMTEXTIDS_H
#define TARGET_GAME_UI_CORE_PLATFORMTEXTIDS_H

// Ids of texts that each platform has its own version of. MEMCARD_TEXT_ID and HDD_TEXT_ID name the text of a memory card
// dialog for the kind of device that it is about.
#if defined(EA_PLATFORM_PS2)
#define PLATFORM_TEXT_ID(id) "ps2_" id
#define CALLOUT_TEXT_ID(id) "callout_" id
#define MEMCARD_TEXT_ID(id) PLATFORM_TEXT_ID(id "_body")
#define HDD_TEXT_ID(id) PLATFORM_TEXT_ID(id "_hdd_body")
#elif defined(EA_PLATFORM_REVOLUTION)
#define PLATFORM_TEXT_ID(id) "ngc_" id
#define CALLOUT_TEXT_ID(id) "callout_wii_" id
#define MEMCARD_TEXT_ID(id) NULL
#define HDD_TEXT_ID(id) PLATFORM_TEXT_ID(id "_body")
#else
#error "The text ids of this platform are not defined"
#endif

#endif
