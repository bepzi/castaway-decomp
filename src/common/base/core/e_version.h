#ifndef COMMON_BASE_CORE_E_VERSION_H
#define COMMON_BASE_CORE_E_VERSION_H

// What a build is made of. The disc being built (VERSION_NA or VERSION_EU, from the command line) picks
// its features here, and the code asks for the feature, not the disc. Only what belongs to one disc
// alone (its product codes, its build time) asks for VERSION_NA or VERSION_EU.
//
// A build of neither disc names its features on the command line: E_VIDEO_PAL or E_VIDEO_NTSC (NTSC
// when neither is given), and E_LOCALIZATION if it is wanted.
// Where a disc has a thing of its own, such a build has a fallback: product codes of its own (CUST) that
// belong to no disc.
//
// FORCE_WII_MATCH, on by default, asks for the disc's exact bytes: the lines and the build time of the
// original build, and the code whose only purpose is to steer the original compiler. Without it the
// compiler's own line and time are used, and that code is left out.

#if defined(VERSION_EU)
#define E_VIDEO_PAL
#define E_LOCALIZATION
#elif defined(VERSION_NA)
#define E_VIDEO_NTSC
#endif

#if defined(E_VIDEO_PAL) && defined(E_VIDEO_NTSC)
#error E_VIDEO_PAL and E_VIDEO_NTSC are both defined
#endif

// E_VIDEO_PAL: the 50 Hz video mode and what follows from it (frame step, picture width).
// E_VIDEO_NTSC: the 60 Hz video mode.
#if !defined(E_VIDEO_PAL) && !defined(E_VIDEO_NTSC)
#define E_VIDEO_NTSC
#endif

// E_LOCALIZATION: the console's language setting is read, the language selection screen is shown
// and the texts and pictures follow the language. Without it the game is English only.

#endif
