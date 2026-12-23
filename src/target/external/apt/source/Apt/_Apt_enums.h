#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APT_ENUMS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APT_ENUMS_H

enum AptOptFlag
{
    AptOptFlag_FastStack = 1 << 0,
    AptOptFlag_Unknown1 = 1 << 1,
    AptOptFlag_OptimizedDraw = 1 << 2
};

enum AptTextFlag
{
    AptTextFlag_Allocated = 1 << 0,
    AptTextFlag_Text = 1 << 1,
    AptTextFlag_Layout = 1 << 2,
    AptTextFlag_AutoSizeOn = 1 << 3,
    AptTextFlag_AutoSize = 1 << 4,
    AptTextFlag_Background = 1 << 5,
    AptTextFlag_BackgroundColor = 1 << 6,
    AptTextFlag_Border = 1 << 7,
    AptTextFlag_BorderColor = 1 << 8,
    AptTextFlag_Scroll = 1 << 9,
    AptTextFlag_TextColor = 1 << 10,
    AptTextFlag_WordWrap = 1 << 12,
    AptTextFlag_Height = 1 << 13,
    AptTextFlag_Width = 1 << 14,
    AptTextFlag_TextFormat = 1 << 16,
    AptTextFlag_Alignment = 1 << 17
};

enum AptFontStyle
{
    AptFontStyle_Bold = 1 << 0,
    AptFontStyle_Default = 1 << 1,
    AptFontStyle_Italic = 1 << 4,
    AptFontStyle_Underline = 1 << 8,
    AptFontStyle_BoldSet = 1 << 16,
    AptFontStyle_ItalicSet = 1 << 20,
    AptFontStyle_UnderlineSet = 1 << 24
};

enum AptEventFlag
{
    AptEventFlag_Load = 1 << 0,
    AptEventFlag_EnterFrame = 1 << 1,
    AptEventFlag_Unload = 1 << 2,
    AptEventFlag_MouseMove = 1 << 3,
    AptEventFlag_MouseDown = 1 << 4,
    AptEventFlag_MouseUp = 1 << 5,
    AptEventFlag_KeyDown = 1 << 6,
    AptEventFlag_KeyUp = 1 << 7,
    AptEventFlag_Data = 1 << 8,
    AptEventFlag_Initialize = 1 << 9,
    AptEventFlag_Press = 1 << 10,
    AptEventFlag_Release = 1 << 11,
    AptEventFlag_ReleaseOutside = 1 << 12,
    AptEventFlag_RollOver = 1 << 13,
    AptEventFlag_RollOut = 1 << 14,
    AptEventFlag_DragOver = 1 << 15,
    AptEventFlag_DragOut = 1 << 16,
    AptEventFlag_KeyPress = 1 << 17,
    AptEventFlag_Construct = 1 << 18,
    AptEventFlag_MouseWheel = 1 << 19
};

static const int AptEventFlag_KeyMask = AptEventFlag_KeyDown | AptEventFlag_KeyUp | AptEventFlag_KeyPress;
static const int AptEventFlag_ClipMask =
    AptEventFlag_Load | AptEventFlag_EnterFrame | AptEventFlag_Unload | AptEventFlag_Data | AptEventFlag_KeyMask;

enum AptButtonTransition
{
    AptButtonTransition_IdleToOverUp = 1 << 0,
    AptButtonTransition_OverUpToIdle = 1 << 1,
    AptButtonTransition_OverUpToOverDown = 1 << 2,
    AptButtonTransition_OverDownToOverUp = 1 << 3,
    AptButtonTransition_OverDownToOutDown = 1 << 4,
    AptButtonTransition_OutDownToOverDown = 1 << 5,
    AptButtonTransition_OutDownToIdle = 1 << 6,
    AptButtonTransition_IdleToOverDown = 1 << 7,
    AptButtonTransition_OverDownToIdle = 1 << 8
};

enum AptCharacterButtonRecordState
{
    AptCharacterButtonRecordState_None = 0,
    AptCharacterButtonRecordState_Up = 1,
    AptCharacterButtonRecordState_Over = 2,
    AptCharacterButtonRecordState_Down = 4,
    AptCharacterButtonRecordState_HitTest = 8
};

enum AptInputController
{
    AptInputController_Keyboard = 0,
    AptInputController_Mouse = 1,
    AptInputController_Gamepad0 = 2,
    AptInputController_Gamepad1 = 3,
    AptInputController_Gamepad2 = 4,
    AptInputController_Gamepad3 = 5,
    AptInputController_Gamepad4 = 6,
    AptInputController_Gamepad5 = 7,
    AptInputController_Gamepad6 = 8,
    AptInputController_Gamepad7 = 9,

    AptInputController_NumControllers
};

enum AptInputState
{
    AptInputState_Pressed = 0,
    AptInputState_Released = 1,
    AptInputState_NumStates = 2,
    AptInputState_WheelUp = 3,
    AptInputState_WheelDown = 4,
    AptInputState_MouseMove = 5
};

static const int kAptInputKindMask = 0x3;
static const int kAptInputKindUnknown0 = 0;
static const int kAptInputKindButton = 1;
static const int kAptInputKindCheckpoint = 2;
static const int kAptInputKindCommand = 3;
static const int kAptInputControllerShift = 2;
static const int kAptInputControllerMask = 0xFF;
static const int kAptInputStateShift = 10;
static const int kAptInputStateMask = 0x7F;
static const int kAptInputTypeShift = 17;

enum AptColourChannel
{
    AptColourChannel_Alpha = 0,
    AptColourChannel_Red = 1,
    AptColourChannel_Green = 2,
    AptColourChannel_Blue = 3
};

static const unsigned int kAptColourAlphaMask = 0xFF000000;
static const unsigned int kAptColourRedMask = 0x00FF0000;
static const unsigned int kAptColourGreenMask = 0x0000FF00;
static const unsigned int kAptColourBlueMask = 0x000000FF;
static const unsigned int kAptColourRGBMask = kAptColourRedMask | kAptColourGreenMask | kAptColourBlueMask;
static const unsigned int kAptColourBlack = 0xFF000000;
static const unsigned int kAptColourWhite = 0xFFFFFFFF;
static const int kAptColourAlphaShift = 24;
static const int kAptColourRedShift = 16;
static const int kAptColourGreenShift = 8;

enum AptInputType
{
    AptInputType_MouseButton0 = 0,
    AptInputType_Left = 1,
    AptInputType_Right = 2,
    AptInputType_Home = 3,
    AptInputType_End = 4,
    AptInputType_Insert = 5,
    AptInputType_Delete = 6,
    AptInputType_Backspace = 8,
    AptInputType_Enter = 13,
    AptInputType_Up = 14,
    AptInputType_Down = 15,
    AptInputType_PgUp = 16,
    AptInputType_PgDn = 17,
    AptInputType_Tab = 18,
    AptInputType_Escape = 19,
    AptInputType_ASCII32 = 32,
    AptInputType_ASCII126 = 126,
    AptInputType_MouseMovement = 200,
    AptInputType_PadSelect = 300,
    AptInputType_PadBack = 300,
    AptInputType_PadStart = 301,
    AptInputType_PadCross = 302,
    AptInputType_PadA = 302,
    AptInputType_PadCircle = 303,
    AptInputType_PadB = 303,
    AptInputType_PadTriangle = 304,
    AptInputType_PadX = 304,
    AptInputType_PadSquare = 305,
    AptInputType_PadY = 305,
    AptInputType_PadL1 = 306,
    AptInputType_PadBlack = 306,
    AptInputType_PadR1 = 307,
    AptInputType_PadWhite = 307,
    AptInputType_PadZTrigger = 307,
    AptInputType_PadL2 = 308,
    AptInputType_PadL = 308,
    AptInputType_PadR2 = 309,
    AptInputType_PadR = 309,
    AptInputType_PadL3 = 310,
    AptInputType_PadR3 = 311,
    AptInputType_Connected = 400,
    AptInputType_Disconnected = 401,
    AptInputType_LeftAnalogStick = 501,
    AptInputType_RightAnalogStick = 502,

    AptInputType_NumInputs
};

enum AptStringAlignment
{
    AptStringAlignment_Left = 0,
    AptStringAlignment_Right = 1,
    AptStringAlignment_Center = 2,
    AptStringAlignment_None = 3,
    AptStringAlignment_Justify = 4
};

#endif
