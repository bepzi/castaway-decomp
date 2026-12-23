#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTSPRITEMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTSPRITEMEMBERS_H

#include "target/external/apt/source/Apt/_Apt_enums.h"

struct SpriteMembers
{
    char* szName;
    int nIndex;
};

enum SpriteMemberId
{
    SpriteMember_x = 1,
    SpriteMember_y = 2,
    SpriteMember_xscale = 3,
    SpriteMember_yscale = 4,
    SpriteMember_currentframe = 5,
    SpriteMember_totalframes = 6,
    SpriteMember_alpha = 7,
    SpriteMember_visible = 8,
    SpriteMember_width = 9,
    SpriteMember_height = 10,
    SpriteMember_rotation = 11,
    SpriteMember_target = 12,
    SpriteMember_framesloaded = 13,
    SpriteMember_name = 14,
    SpriteMember_droptarget = 15,
    SpriteMember_url = 16,
    SpriteMember_highquality = 17,
    SpriteMember_focusrect = 18,
    SpriteMember_soundbuftime = 19,
    SpriteMember_quality = 20,
    SpriteMember_xmouse = 21,
    SpriteMember_ymouse = 22,
    SpriteMember_extern = 23,
    SpriteMember_setInterval = 24,
    SpriteMember_clearInterval = 25,
    SpriteMember_isNaN = 26,
    SpriteMember_unescape = 27,
    SpriteMember_escape = 28,
    SpriteMember_Boolean = 29,
    SpriteMember_attachMovie = 100,
    SpriteMember_duplicateMovieClip = 101,
    SpriteMember_getURL = 102,
    SpriteMember_gotoAndPlay = 103,
    SpriteMember_gotoAndStop = 104,
    SpriteMember_loadMovie = 105,
    SpriteMember_loadVariables = 106,
    SpriteMember_play = 107,
    SpriteMember_prevFrame = 108,
    SpriteMember_removeMovieClip = 109,
    SpriteMember_stop = 110,
    SpriteMember_getBytesLoaded = 111,
    SpriteMember_getBytesTotal = 112,
    SpriteMember_nextFrame = 113,
    SpriteMember_createTextField = 114,
    SpriteMember_getDepth = 115,
    SpriteMember_createEmptyMovieClip = 116,
    SpriteMember_getBounds = 117,
    SpriteMember_hitTest = 118,
    SpriteMember_removeTextField = 119,
    SpriteMember_swapDepths = 120,
    SpriteMember_unloadMovie = 121,
    SpriteMember_setMask = 122,
    SpriteMember_getNewTextFormat = 123,
    SpriteMember_getTextFormat = 124,
    SpriteMember_setTextFormat = 125,
    SpriteMember_startDrag = 126,
    SpriteMember_localToGlobal = 127,
    SpriteMember_onData = 200,
    SpriteMember_onDragOut = 201,
    SpriteMember_onDragOver = 202,
    SpriteMember_onEnterFrame = 203,
    SpriteMember_onKeyDown = 204,
    SpriteMember_onKeyUp = 205,
    SpriteMember_onKillFocus = 206,
    SpriteMember_onLoad = 207,
    SpriteMember_onMouseDown = 208,
    SpriteMember_onMouseMove = 209,
    SpriteMember_onMouseUp = 210,
    SpriteMember_onPress = 211,
    SpriteMember_onRelease = 212,
    SpriteMember_onReleaseOutside = 213,
    SpriteMember_onRollOut = 214,
    SpriteMember_onRollOver = 215,
    SpriteMember_onSetFocus = 216,
    SpriteMember_onUnload = 217,
    SpriteMember_onMouseWheel = 218,
};

static const int aSpriteGperfToActionFlag[] = {
    AptEventFlag_Data,
    AptEventFlag_DragOut,
    AptEventFlag_DragOver,
    AptEventFlag_EnterFrame,
    AptEventFlag_KeyDown,
    AptEventFlag_KeyUp,
    -1,
    AptEventFlag_Load,
    AptEventFlag_MouseDown,
    AptEventFlag_MouseMove,
    AptEventFlag_MouseUp,
    AptEventFlag_Press,
    AptEventFlag_Release,
    AptEventFlag_ReleaseOutside,
    AptEventFlag_RollOut,
    AptEventFlag_RollOver,
    -1,
    AptEventFlag_Unload,
    AptEventFlag_MouseWheel,
};

class SpriteMembersIndex
{
public:
    static SpriteMembers* in_word_set(const char* str, unsigned int len);
    static unsigned int hash(const char* str, unsigned int len);
};

#endif
