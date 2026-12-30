; ==================================================================================================
; Title:      Flight3D_Main.inc
; Author:     G. Friedrich
; Version:    See Flight3D.asm
; Purpose:    ObjAsm Flight3D Application: window, inputs, menu and texts.
; ==================================================================================================


CLSSTYLE            equ   0
APPSTYLE            equ   WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN
APPEXSTYLE          equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH        equ   1280                          ;Sizes in pixels at 96 DPI
CLIENT_HEIGHT       equ   720
MIN_WIDTH           equ   860                           ;The page "How to fly" needs this size
MIN_HEIGHT          equ   600
HUD_MARGIN          equ   18                            ;Distance of the texts to the edge [pixel], see dMargin

SCREEN_MENU         equ   0                             ;The plane flies a circle in the background
SCREEN_GAME         equ   1

ROW_START           equ   0                             ;Lines of the menu
ROW_HELP            equ   1
ROW_FIELD           equ   2
ROW_PLACE           equ   3
ROW_WIND            equ   4
ROW_CLOUDS          equ   5
ROW_LEVEL           equ   6
ROW_INVERT          equ   7
ROW_SOUND           equ   8
ROW_EXIT            equ   9
ROW_COUNT           equ   10

HELP_LINES          equ   12                            ;Table of the page "How to fly"
HELP_NOTES          equ   6
CLICK_WAIT          equ   1000                          ;A click acts so long after a crash [ms]
MOUSE_WAKE          equ   6                             ;The mouse steers after this movement [pixel]

CStr szFlightApp, "OAC_Flight3D"

Object Application, ApplicationID, NeoApp               ;Window with the menu in its caption
  StaticMethod      ChangeRow,    SDWORD
  RedefineMethod    Done
  StaticMethod      DrawFinder
  StaticMethod      DrawHelp
  StaticMethod      DrawHud
  StaticMethod      AdaptSize
  StaticMethod      DrawInfo
  StaticMethod      DrawMenu
  StaticMethod      DrawPicture
  StaticMethod      DrawScore,        HDC, SDWORD
  StaticMethod      KeepScore
  StaticMethod      SetPart,          REAL4
  RedefineMethod    Init
  StaticMethod      NextPicture
  StaticMethod      MakeFonts
  RedefineMethod    Layout
  RedefineMethod    OnActivate,   WPARAM, LPARAM
  RedefineMethod    OnDpiChanged, WPARAM, LPARAM
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnNeoCapColor, WPARAM, LPARAM
  RedefineMethod    OnSysCommand, WPARAM, LPARAM
  RedefineMethod    Paint,        PRECT
  StaticMethod      PadKey,       DWORD
  StaticMethod      ReadKeys
  StaticMethod      ReadMouse,    POINTER, POINTER
  StaticMethod      ReadOptions
  StaticMethod      ReadPad
  StaticMethod      ReleaseKeys
  StaticMethod      RowAt,        LPARAM
  StaticMethod      ShakePad
  StaticMethod      ShowChecks
  StaticMethod      ShowField
  StaticMethod      ShowMenu
  StaticMethod      ShowPicture,  HDC
  StaticMethod      SetClouds
  StaticMethod      StartGame
  StaticMethod      StopLoops
  StaticMethod      Startup
  StaticMethod      ToggleFullScreen
  StaticMethod      ToggleHelp
  StaticMethod      UpdateMouse
  StaticMethod      WriteOptions

  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnEnterMenu,  WM_ENTERMENULOOP
  VirtualEvent      OnGetMinMaxInfo, WM_GETMINMAXINFO
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButton,    WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,  WM_LBUTTONUP
  VirtualEvent      OnMouseMove,  WM_MOUSEMOVE
  VirtualEvent      OnRButton,    WM_RBUTTONDOWN
  VirtualEvent      OnRButtonRelease, WM_RBUTTONUP
  VirtualEvent      OnSetCursor,  WM_SETCURSOR
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP
  VirtualEvent      OnWheel,      WM_MOUSEWHEEL

  Embed     Menu,   NeoMenu
  Embed     Scene,  D3Scene                             ;D3Engine objects of the game
  Embed     Camera, D3RasterCamera                      ;Size of the window
  Embed     Small,  D3RasterCamera                      ;Smaller picture for slow processors, see AdaptSize
  Embed     Land,   FlightLand
  Embed     Cabin,  FlightCabin                         ;Cockpit
  Embed     Light,  FlightLight                         ;Second pass over the picture
  Embed     Clouds, FlightCloud
  Embed     Models, FlightModels
  Embed     Panel,  FlightPanel
  Embed     Sound,  SoundMixer
  Embed     Pad,    XInputPad                           ;Game controller
  Embed     Game,   FlightGame
  Embed     Finder, FlightFinder                        ;Markers of the airfields and map

  DefineVariable    bReady,       DWORD,    FALSE       ;Everything is loaded
  DefineVariable    r4Time,       REAL4,    0.0         ;Time step of this picture [s]
  DefineVariable    qCounter,     QWORD,    0
  DefineVariable    qFrequency,   QWORD,    1
  DefineVariable    r4RenderMs,   REAL4,    0.0         ;Average time to draw a picture
  DefineVariable    r4Part,       REAL4,    1.0         ;Size of the calculated picture, 1 = window
  DefineVariable    dSlow,        DWORD,    0           ;Number of slow or fast pictures one after the other
  DefineVariable    dFast,        DWORD,    0
  DefineVariable    r4StepMs,     REAL4,    16.0        ;Average time between pictures
  DefineVariable    bActive,      DWORD,    FALSE
  DefineVariable    bPause,       DWORD,    FALSE
  DefineVariable    bFullScreen,  DWORD,    FALSE
  DefineVariable    bShowInfo,    DWORD,    FALSE
  DefineVariable    bSoundOn,     DWORD,    TRUE        ;The next ones are stored in Flight3D.ini
  DefineVariable    bFinder,      DWORD,    TRUE        ;Markers of the airfields and map
  DefineVariable    bInvert,      DWORD,    FALSE
  DefineVariable    bEasy,        DWORD,    TRUE
  DefineVariable    dPlace,       DWORD,    START_RUNWAY ;The flight begins here
  DefineVariable    dField,       DWORD,    0           ;Airfield
  DefineVariable    dWind,        DWORD,    WIND_LIGHT
  DefineVariable    dClouds,      DWORD,    CLOUDS_FEW
  DefineVariable    dBest,        DWORD,    AIRFIELD_COUNT dup(0) ;Best landing on each airfield
  DefineVariable    bRecord,      DWORD,    FALSE       ;The last landing was the best one
  DefineVariable    dScreen,      DWORD,    SCREEN_MENU
  DefineVariable    dRow,         DWORD,    ROW_START
  DefineVariable    bPad,         DWORD,    FALSE       ;A game controller is connected
  DefineVariable    bPadUsed,     DWORD,    FALSE       ;The controller was used after the last key or click
  DefineVariable    bPadText,     DWORD,    FALSE       ;The texts name the buttons of the controller
  DefineVariable    dPadStick,    DWORD,    0           ;PAD_xxx, directions of the left stick in the menu
  DefineVariable    dWasState,    DWORD,    STATE_FLY   ;Of the last picture, for the vibration
  DefineVariable    sdMouseX,     SDWORD,   0           ;Pointer in the picture
  DefineVariable    sdMouseY,     SDWORD,   0
  DefineVariable    sdRestX,      SDWORD,   0           ;Pointer when the mouse did not steer
  DefineVariable    sdRestY,      SDWORD,   0
  DefineVariable    sdLookX,      SDWORD,   0           ;Pointer when the right button was pressed
  DefineVariable    sdLookY,      SDWORD,   0
  DefineVariable    bLook,        DWORD,    FALSE       ;Right mouse button: the mouse moves the head
  DefineVariable    bMouse,       DWORD,    FALSE       ;The mouse steers, until a key or the controller steers
  DefineVariable    bMouseHeld,   DWORD,    FALSE       ;The pointer stays in the window and is hidden
  DefineVariable    dFlyTick,     DWORD,    0           ;Last time without a crash [ms]
  DefineVariable    bTrigger,     DWORD,    FALSE       ;Left mouse button: brakes
  DefineVariable    r4KeyX,       REAL4,    0.0         ;Keys move the stick smoothly
  DefineVariable    r4KeyY,       REAL4,    0.0
  DefineVariable    r4KeyR,       REAL4,    0.0
  DefineVariable    r4Flown,      REAL4,    0.0         ;Time since the start of the flight
  DefineVariable    bHelp,        DWORD,    FALSE       ;Page "How to fly"
  DefineVariable    bHelpPause,   DWORD,    FALSE       ;The page has stopped the game
  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    dMargin,      DWORD,    HUD_MARGIN  ;HUD_MARGIN in the DPI of the window
  DefineVariable    hTextFont,    HFONT,    0
  DefineVariable    hMapFont,     HFONT,    0
  DefineVariable    hBigFont,     HFONT,    0
  DefineVariable    hHugeFont,    HFONT,    0
  DefineVariable    xSavedStyle,  XWORD,    0
  DefineVariable    Placement,    WINDOWPLACEMENT,  {}
  DefineVariable    dSavedDpi,    DWORD,    96          ;DPI that belongs to Placement
  DefineVariable    bRestore,     DWORD,    FALSE       ;The window gets the old place back
  DefineVariable    bKeys,        BYTE,     256 dup(FALSE)
ObjectEnd

.const
r4MaxStep         REAL4     0.05                        ;Longest time step of a picture [s]
r4Average         REAL4     0.05
r8Thousand        REAL8     1000.0                      ;ms per second
r4NoWait          REAL4     13.0                        ;[ms]
r4Thousand        REAL4     1000.0

CStr szTexField0,  "TEX_FIELD0"
CStr szTexField1,  "TEX_FIELD1"
CStr szTexField2,  "TEX_FIELD2"
CStr szTexField3,  "TEX_FIELD3"
CStr szTexField4,  "TEX_FIELD4"
CStr szTexField5,  "TEX_FIELD5"
CStr szTexGrass,   "TEX_GRASS"
CStr szTexAsphalt, "TEX_ASPHALT"
CStr szTexRunway,  "TEX_RUNWAY"
CStr szTexRun36,   "TEX_RUN36"
CStr szTexRun18,   "TEX_RUN18"
CStr szTexRun05,   "TEX_RUN05"
CStr szTexRun23,   "TEX_RUN23"
CStr szTexRun09,   "TEX_RUN09"
CStr szTexRun27,   "TEX_RUN27"
CStr szTexHull,    "TEX_HULL"
CStr szPlace0,     "on the runway"
CStr szPlace1,     "on the approach"
CStr szField0,     "Lakeside"
CStr szField1,     "Hillcrest"
CStr szField2,     "Westfield"
CStr szField3,     "Meadow, short"
CStr szWind0,      "calm"
CStr szWind1,      "light"
CStr szWind2,      "fresh"
CStr szWind3,      "strong, gusts"
CStr szClouds0,    "none"
CStr szClouds1,    "a few"
CStr szClouds2,    "many"
CStr szClouds3,    "overcast"
CStr szScore0,     "Soft touch"
CStr szScore1,     "Middle line"
CStr szScore2,     "Right place"
CStr szScore3,     "Straight"
CStr szScore4,     "One touch"
CStr szLevel0,     "Easy"
CStr szLevel1,     "Realistic"
CStr szRowStart,   "Start"
CStr szRowHelp,    "How to fly"
CStr szRowField,   "Airfield"
CStr szRowPlace,   "Begin"
CStr szRowWind,    "Wind"
CStr szRowClouds,  "Clouds"
CStr szRowLevel,   "Flying"
CStr szRowInvert,  "Up means"
CStr szRowSound,   "Sound"
CStr szRowExit,    "Exit"
CStr szNothing,    ""
CStr szHelp00,     ""
CStr szHelp01,     "Keyboard"
CStr szHelp02,     "Mouse"
CStr szHelp03,     "Controller"
CStr szHelp10,     "Wings left, right"
CStr szHelp11,     "Left, Right or A, D"
CStr szHelp12,     "move left, right"
CStr szHelp13,     "left stick"
CStr szHelp20,     "Nose up, down"
CStr szHelp21,     "Up, Down or W, S"
CStr szHelp22,     "move up, down"
CStr szHelp23,     "left stick"
CStr szHelp30,     "Throttle"
CStr szHelp31,     "Page Up, Page Down or +, -"
CStr szHelp32,     "wheel"
CStr szHelp33,     "RT, LT"
CStr szHelp40,     "Brakes"
CStr szHelp41,     "Space or B"
CStr szHelp42,     "left button"
CStr szHelp43,     "A"
CStr szHelp50,     "Flaps down, up"
CStr szHelp51,     "F, V"
CStr szHelp52,     "-"
CStr szHelp53,     "X, Y"
CStr szHelp60,     "Rudder"
CStr szHelp61,     "Q, E"
CStr szHelp62,     "-"
CStr szHelp63,     "LB, RB"
CStr szHelp70,     "Trim"
CStr szHelp71,     "Home, End"
CStr szHelp72,     "-"
CStr szHelp73,     "cross up, down"
CStr szHelp80,     "Look around"
CStr szHelp81,     "J, L, I, K"
CStr szHelp82,     "hold right button"
CStr szHelp83,     "right stick"
CStr szHelp90,     "Seat or from behind"
CStr szHelp91,     "C"
CStr szHelp92,     "-"
CStr szHelp93,     "B"
CStr szHelpB0,     "Marker and map"
CStr szHelpB1,     "M"
CStr szHelpB2,     "-"
CStr szHelpB3,     "cross left, right"
CStr szHelpA0,     "Pause, new flight"
CStr szHelpA1,     "Esc, F2"
CStr szHelpA2,     "-"
CStr szHelpA3,     "Start"
CStr szNote0,      "Take-off: full throttle, stay in the middle, at 100 km/h (54 knots) raise the nose a little. Climb with 110 to 130 km/h."
CStr szNote1,      "Landing: throttle back, flaps down, 110 to 120 km/h. Left of the runway are four lamps: two white and two red are right."
CStr szNote2,      "More red lamps: too low, more throttle. Above the runway: throttle back, raise the nose a little, let it sink, then brake."
CStr szNote4,      "Wind: begin and land against it, the windsocks show it. Easy helps to stay on the middle line. Up to 100 points for each landing."
CStr szNote5,      "The marker names the nearest airfield, an arrow at the edge shows where to turn. White lights lead to each runway."
CStr szNote3,      "Easy: the plane keeps wings and nose where you left them. Realistic: you do everything, also trim and rudder. F7 changes it."
CStr szHint00,     "Full throttle: hold Page Up"
CStr szHint01,     "Full throttle: hold RT or Page Up"
CStr szHint10,     "Stay in the middle of the runway: steer left and right"
CStr szHint20,     "Fast enough: raise the nose a little"
CStr szHint30,     "You are flying. Nose a little above the horizon, climb"
CStr szHint40,     "High enough? Less throttle: Page Down"
CStr szHint41,     "High enough? Less throttle: LT or Page Down"
CStr szHint50,     "To the runway. Two white and two red lamps are right"
CStr szHint60,     "Too low: more throttle"
CStr szHint70,     "Too high: less throttle"
CStr szHint80,     "Throttle back, raise the nose a little, let it sink"
CStr szHint90,     "Throttle back and brake: Space"
CStr szHint91,     "Throttle back and brake: button A or Space"
CStr szHintA0,     "Too slow: nose down, more throttle"
CStr szHintB0,     "F2: new flight. Or full throttle and take off again"
CStr szHintB1,     "Start, Y: new flight. Or full throttle and take off again"
align @WordSize
TextureNames      POINTER   offset szTexField0, offset szTexField1, offset szTexField2, offset szTexField3
                  POINTER   offset szTexField4, offset szTexField5, offset szTexGrass, offset szTexAsphalt
                  POINTER   offset szTexRunway, offset szTexRun36, offset szTexRun18, offset szTexRun05, offset szTexRun23, offset szTexRun09, offset szTexRun27, offset szTexHull
PlaceNames        POINTER   offset szPlace0, offset szPlace1
FieldNames        POINTER   offset szField0, offset szField1, offset szField2, offset szField3
WindNames         POINTER   offset szWind0, offset szWind1, offset szWind2, offset szWind3
CloudNames        POINTER   offset szClouds0, offset szClouds1, offset szClouds2, offset szClouds3
ScoreNames        POINTER   offset szScore0, offset szScore1, offset szScore2, offset szScore3, offset szScore4
ScoreMost         DWORD     35, 20, 25, 10, 10          ;The same as in ScoreTable
LevelNames        POINTER   offset szLevel0, offset szLevel1
RowNames          POINTER   offset szRowStart, offset szRowHelp, offset szRowField, offset szRowPlace
                  POINTER   offset szRowWind, offset szRowClouds, offset szRowLevel, offset szRowInvert
                  POINTER   offset szRowSound, offset szRowExit
HelpTable         POINTER   offset szHelp00, offset szHelp01, offset szHelp02, offset szHelp03
                  POINTER   offset szHelp10, offset szHelp11, offset szHelp12, offset szHelp13
                  POINTER   offset szHelp20, offset szHelp21, offset szHelp22, offset szHelp23
                  POINTER   offset szHelp30, offset szHelp31, offset szHelp32, offset szHelp33
                  POINTER   offset szHelp40, offset szHelp41, offset szHelp42, offset szHelp43
                  POINTER   offset szHelp50, offset szHelp51, offset szHelp52, offset szHelp53
                  POINTER   offset szHelp60, offset szHelp61, offset szHelp62, offset szHelp63
                  POINTER   offset szHelp70, offset szHelp71, offset szHelp72, offset szHelp73
                  POINTER   offset szHelp80, offset szHelp81, offset szHelp82, offset szHelp83
                  POINTER   offset szHelp90, offset szHelp91, offset szHelp92, offset szHelp93
                  POINTER   offset szHelpB0, offset szHelpB1, offset szHelpB2, offset szHelpB3
                  POINTER   offset szHelpA0, offset szHelpA1, offset szHelpA2, offset szHelpA3
HelpNotes         POINTER   offset szNote0, offset szNote1, offset szNote2, offset szNote5, offset szNote4, offset szNote3
HintTexts         POINTER   offset szHint00, offset szHint01
                  POINTER   offset szHint10, offset szHint10
                  POINTER   offset szHint20, offset szHint20
                  POINTER   offset szHint30, offset szHint30
                  POINTER   offset szHint40, offset szHint41
                  POINTER   offset szHint50, offset szHint50
                  POINTER   offset szHint60, offset szHint60
                  POINTER   offset szHint70, offset szHint70
                  POINTER   offset szHint80, offset szHint80
                  POINTER   offset szHint90, offset szHint91
                  POINTER   offset szHintA0, offset szHintA0
                  POINTER   offset szHintB0, offset szHintB1

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  FlightFilePath
; Purpose:    Get the path of the file with the options, in the folder of the EXE.
; Arguments:  Arg1: -> Buffer, MAX_PATH + 32 characters.
; Return:     Nothing.

FlightFilePath proc pBuffer:POINTER
  invoke GetModuleFileName, 0, pBuffer, MAX_PATH
  invoke PathRemoveFileSpec, pBuffer
  invoke StrCat, pBuffer, $OfsCStr("\Flight3D.ini")
  ret
FlightFilePath endp

; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  for Item, <hTextFont, hMapFont, hBigFont, hHugeFont>
    .if [xsi].Item != 0
      invoke DeleteObject, [xsi].Item
    .endif
  endm
  .if [xsi].bReady != FALSE
    OCall [xsi].Pad::XInputPad.Done
    OCall [xsi].Sound::SoundMixer.Done
    mov [xsi].Menu.dClientBar, TRUE                     ;FALSE in full screen. Done destroys the menu only with TRUE
    OCall [xsi].Menu::NeoMenu.Done
  .endif
  OCall [xsi].Game::FlightGame.Done
  OCall [xsi].Finder::FlightFinder.Done
  OCall [xsi].Panel::FlightPanel.Done
  OCall [xsi].Models::FlightModels.Done
  OCall [xsi].Light::FlightLight.Done
  OCall [xsi].Clouds::FlightCloud.Done
  OCall [xsi].Cabin::FlightCabin.Done
  OCall [xsi].Land::FlightLand.Done
  OCall [xsi].Camera::D3RasterCamera.Done
  OCall [xsi].Small::D3RasterCamera.Done
  OCall [xsi].Scene::D3Scene.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      PadInput
; Purpose:    Find out if anything on the game controller is used.
; Arguments:  None.
; Return:     eax = 0 if not. Only for a connected controller.

PadInput macro
  mov eax, [xsi].Pad.State.dButtons
  or eax, [xsi].Pad.State.r4LX
  or eax, [xsi].Pad.State.r4LY
  or eax, [xsi].Pad.State.r4RX
  or eax, [xsi].Pad.State.r4RY
  or eax, [xsi].Pad.State.r4LT
  or eax, [xsi].Pad.State.r4RT
  add eax, eax                                          ;;Without the sign: -0.0 is no movement
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SelectHint
; Purpose:    Choose the text for the keyboard or for the game controller.
; Arguments:  Arg1: Variable, gets -> text.
;             Arg2: Text for the keyboard.
;             Arg3: Text for the game controller.
; Return:     Nothing.

SelectHint macro Target:req, KeyText:req, PadText:req
  c2m Target, $OfsCStr(KeyText), xax
  .if [xsi].bPadText != FALSE
    c2m Target, $OfsCStr(PadText), xax
  .endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      Scaled
; Purpose:    Adapt a distance to the size of the picture.
; Arguments:  Arg1: Distance at a picture height of 720 pixels.
; Return:     eax = distance.

Scaled macro Value:req
  imul eax, [xsi].dUnit, Value
  shr eax, 4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      MenuLine
; Purpose:    Get the upper edge of a line of the menu.
; Arguments:  Arg1: Number of the line, register or variable.
; Return:     eax = y. ecx is changed.

MenuLine macro Row:req
  imul eax, Row, 44                                     ;;Distance of two lines
  add eax, 196                                          ;;Upper edge of the first line
  imul eax, [xsi].dUnit
  shr eax, 4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      FullRect
; Purpose:    Set the rectangle of a text to the whole picture.
; Arguments:  Arg1: Upper edge, at a picture height of 720 pixels.
; Return:     Nothing.

FullRect macro Top_:req
  m2m Rct.left, [xsi].dMargin, eax
  mov eax, [xsi].Camera.dSizeX
  sub eax, [xsi].dMargin
  mov Rct.right, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, 12                                           ;;Distance to the lower edge
  mov Rct.bottom, eax
  Scaled Top_
  mov Rct.top, eax
endm

; --------------------------------------------------------------------------------------------------
; Method:     Application.AdaptSize
; Purpose:    Keep the picture smooth: calculate a smaller picture if the processor is too slow for the
;             window, and a larger one if there is time left. Text and instruments are always sharp.
; Arguments:  None.
; Return:     Nothing.

Method Application.AdaptSize, uses xsi
  local r4New:REAL4

  SetObject xsi
  movss xmm0, [xsi].r4RenderMs
  comiss xmm0, $CReal4(15.5)                            ;[ms] 60 pictures per second need less than 16.6 ms
  .if !CARRY?
    inc [xsi].dSlow
    mov [xsi].dFast, 0
  .else
    mov [xsi].dSlow, 0
    inc [xsi].dFast
    comiss xmm0, $CReal4(10.0)
    .if !CARRY?
      mov [xsi].dFast, 0
    .endif
  .endif
  .if [xsi].dSlow > 45                                  ;About 1 second
    mov [xsi].dSlow, 0
    movss xmm0, [xsi].r4Part
    mulss xmm0, $CReal4(0.88)
    maxss xmm0, $CReal4(0.60)                           ;Not smaller
    comiss xmm0, [xsi].r4Part
    .if CARRY?
      movss r4New, xmm0
      OCall xsi.SetPart, r4New
    .endif
  .elseif [xsi].dFast > 180                             ;About 3 seconds
    mov [xsi].dFast, 0
    movss xmm0, [xsi].r4Part
    comiss xmm0, r4MtOne
    .if CARRY?
      mulss xmm0, $CReal4(1.12)
      movss r4New, xmm0
      OCall xsi.SetPart, r4New
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawInfo
; Purpose:    Write the text of the picture with GDI.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawInfo, uses xbx xdi xsi
  local cText[256]:CHR, Rct:RECT, dFps:DWORD, dMs10:DWORD, dTenth:DWORD, sdValue:SDWORD, pHint:POINTER, sdHigh:SDWORD, sdClimb:SDWORD, sdPower:SDWORD
  local pLevel:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke SetBkMode, xbx, TRANSPARENT
  .if [xsi].bShowInfo != FALSE
    invoke SelectObject, xbx, [xsi].hTextFont
    FullRect 12
    fld r4Thousand
    fdiv [xsi].r4StepMs
    fistp dFps
    fld [xsi].r4RenderMs
    fmul $CReal4(10.0)                                  ;One digit behind the decimal point
    fistp dMs10
    mov eax, dMs10
    xor edx, edx
    mov ecx, 10
    div ecx
    mov dMs10, eax
    mov dTenth, edx
    lea xdi, [xsi].Camera
    .if [xsi].Small.pPixels != NULL
      lea xdi, [xsi].Small
    .endif
    invoke wsprintf, addr cText, $OfsCStr("%u fps, %u.%u ms, %u triangles, %u chunks, %u threads, %u x %u"), \
                     dFps, dMs10, dTenth, [xdi].$Obj(D3RasterCamera).dTriCount, [xsi].Land.dDrawn, \
                     [xdi].$Obj(D3RasterCamera).dThreads, [xdi].$Obj(D3RasterCamera).dSizeX, [xdi].$Obj(D3RasterCamera).dSizeY
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 255, 255)
  .endif

  .if [xsi].bHelp != FALSE
    OCall xsi.DrawHelp
    invoke GdiFlush
    ExitMethod
  .endif

  .if [xsi].dScreen == SCREEN_MENU
    OCall xsi.DrawMenu
    invoke GdiFlush
    ExitMethod
  .endif

  ;Speed, height, engine: left side
  invoke SelectObject, xbx, [xsi].hTextFont
  FullRect 12
  fld [xsi].Game.Plane.r4Speed
  fmul $CReal4(3.6)                                     ;km/h
  fistp sdValue
  fld [xsi].Game.Plane.r4Clear
  fistp sdHigh
  .if SDWORD ptr sdHigh < 0
    mov sdHigh, 0
  .endif
  invoke wsprintf, addr cText, $OfsCStr("%i km/h    %i m above the ground"), sdValue, sdHigh
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, $RGB(255, 255, 255)
  Scaled 24
  sub Rct.bottom, eax
  fld [xsi].Game.Plane.r4Throttle
  fmul $CReal4(100.0)                                   ;Percent
  fistp sdPower
  fld [xsi].Game.Plane.r4Brake
  fistp sdClimb
  c2m pHint, offset szNothing, xax
  .if sdClimb != 0
    c2m pHint, $OfsCStr("Brakes"), xax
  .endif
  invoke wsprintf, addr cText, $OfsCStr("Throttle %i %%    Flaps %u    %s"), sdPower, [xsi].Game.Plane.dFlaps, pHint
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, $RGB(220, 226, 236)
  FullRect 12
  mov eax, [xsi].bEasy
  xor eax, 1
  lea xcx, LevelNames
  m2m pLevel, [xcx + sizeof(POINTER)*xax], xdx
  invoke WriteShadowText, xbx, pLevel, addr Rct, DT_RIGHT or DT_TOP, $RGB(220, 226, 236)
  .if [xsi].dWind != WIND_CALM                          ;Speed and direction it comes from
    Scaled 24
    add Rct.top, eax
    fld [xsi].Game.Plane.Wind.r4X
    fmul st(0), st(0)
    fld [xsi].Game.Plane.Wind.r4Z
    fmul st(0), st(0)
    faddp st(1), st(0)
    fsqrt
    fmul $CReal4(3.6)                                   ;km/h
    fistp sdValue
    fld [xsi].Game.r4WindYaw
    fmul r4PnDeg
    fadd $CReal4(900.0)                                 ;180 + 2*360: positive
    fistp sdHigh
    mov eax, sdHigh
    xor edx, edx
    mov ecx, 360
    div ecx
    mov sdHigh, edx
    invoke wsprintf, addr cText, $OfsCStr("Wind %i km/h from %03i"), sdValue, sdHigh
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(220, 226, 236)
  .endif

  ;Middle
  FullRect 60
  .if [xsi].bPause != FALSE
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("Pause"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    Scaled 106
    add Rct.top, eax
    invoke SelectObject, xbx, [xsi].hTextFont
    SelectHint pHint, "Esc or click: go on    F1: how to fly    F2: new flight    Enter: menu", \
               "Button A or click: go on    Back: how to fly    Y: new flight    B: menu"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
    invoke GdiFlush
    ExitMethod
  .endif
  .if [xsi].Game.dState == STATE_CRASH
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, [xsi].Game.pMessage, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 130, 100)
    Scaled 46
    add Rct.top, eax
    invoke SelectObject, xbx, [xsi].hTextFont
    SelectHint pHint, "Enter or click: try again    Esc: pause and menu", "Button A or Enter: try again    Start: pause and menu"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
    invoke GdiFlush
    ExitMethod
  .endif
  .if [xsi].Game.r4Message != 0 && [xsi].Game.pMessage != NULL
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, [xsi].Game.pMessage, addr Rct, DT_CENTER or DT_TOP, $RGB(150, 255, 190)
    Scaled 44
    add Rct.top, eax
    invoke SelectObject, xbx, [xsi].hTextFont
    .if [xsi].Game.bScored != FALSE
      OCall xsi.DrawScore, xbx, Rct.top
      invoke GdiFlush
      ExitMethod
    .endif
    fld [xsi].Game.r4Sink
    fmul $CReal4(10.0)                                  ;One digit behind the decimal point
    fistp dMs10
    mov eax, dMs10
    xor edx, edx
    mov ecx, 10
    div ecx
    mov dMs10, eax
    mov dTenth, edx
    invoke wsprintf, addr cText, $OfsCStr("Speed at the touch: %u.%u m/s downwards"), dMs10, dTenth
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(220, 226, 236)
  .elseif [xsi].bEasy != FALSE && [xsi].Game.dHint != HINT_NONE
    invoke SelectObject, xbx, [xsi].hBigFont
    mov eax, [xsi].Game.dHint
    add eax, eax
    .if [xsi].bPadText != FALSE
      inc eax
    .endif
    lea xcx, HintTexts
    m2m pHint, [xcx + sizeof(POINTER)*xax], xdx
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 226, 130)
  .endif

  invoke SelectObject, xbx, [xsi].hTextFont
  FullRect 12
  SelectHint pHint, "F1: how to fly", "F1 or Back: how to fly"
  invoke WriteShadowText, xbx, pHint, addr Rct, DT_LEFT or DT_TOP, $RGB(220, 226, 236)

  ;Keys, only at the start
  mov eax, [xsi].r4Flown                                ;Not negative: compare like integers
  .if eax < 41A00000h                                   ;20 s
    FullRect 116
    invoke WriteShadowText, xbx, $OfsCStr("Arrows or W A S D: fly    Page Up, Page Down: throttle    Space: brakes    F, V: flaps    C: view    J L I K: look"), \
                            addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
    Scaled 24
    add Rct.top, eax
    invoke WriteShadowText, xbx, $OfsCStr("Mouse: fly    Wheel: throttle    Left button: brakes    Right button: look    M: marker and map"), \
                            addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
    .if [xsi].bEasy == FALSE
      Scaled 24
      add Rct.top, eax
      SelectHint pHint, "Realistic: Q and E turn the plane on the ground, the propeller pulls it to the left", \
                 "Realistic: LB and RB turn the plane on the ground, the propeller pulls it to the left"
      invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
    .endif
    .if [xsi].bPad != FALSE
      Scaled 24
      add Rct.top, eax
      invoke WriteShadowText, xbx, $OfsCStr("Left stick: fly    RT, LT: throttle    A: brakes    X, Y: flaps    B: view    Right stick: look    Start: pause"), \
                              addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
    .endif
  .endif
  invoke GdiFlush                                       ;The next picture is drawn without GDI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMenu
; Purpose:    Write the menu. DrawPicture has drawn the bar of the selected line.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawMenu, uses xbx xdi xsi
  local cText[64]:CHR, Rct:RECT, dColor:DWORD, pLabel:POINTER, pValue:POINTER, dBestOne:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  FullRect 84
  invoke SelectObject, xbx, [xsi].hHugeFont
  invoke WriteShadowText, xbx, $OfsCStr("Flight3D"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
  invoke SelectObject, xbx, [xsi].hBigFont
  xor edi, edi
  .while edi < ROW_COUNT
    lea xax, RowNames
    m2m pLabel, [xax + sizeof(POINTER)*xdi], xcx
    c2m pValue, offset szNothing, xax
    .if edi == ROW_PLACE
      mov eax, [xsi].dPlace
      lea xcx, PlaceNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_FIELD
      mov eax, [xsi].dField
      m2m dBestOne, [xsi + 4*xax].$Obj(Application).dBest, edx
      lea xcx, FieldNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
      .if dBestOne != 0
        invoke wsprintf, addr cText, $OfsCStr("%s, best %u"), pValue, dBestOne
        lea xax, cText
        mov pValue, xax
      .endif
    .elseif edi == ROW_WIND
      mov eax, [xsi].dWind
      lea xcx, WindNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_CLOUDS
      mov eax, [xsi].dClouds
      lea xcx, CloudNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_LEVEL
      mov eax, [xsi].bEasy
      xor eax, 1
      lea xcx, LevelNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_INVERT
      c2m pValue, $OfsCStr("nose up"), xax
      .if [xsi].bInvert != FALSE
        c2m pValue, $OfsCStr("nose down"), xax
      .endif
    .elseif edi == ROW_SOUND
      c2m pValue, $OfsCStr("off"), xax
      .if [xsi].bSoundOn != FALSE
        c2m pValue, $OfsCStr("on"), xax
      .endif
    .endif
    mov dColor, $RGB(230, 232, 240)
    .if edi == [xsi].dRow
      mov dColor, $RGB(255, 206, 70)
    .endif
    MenuLine edi
    mov Rct.top, eax
    mov eax, [xsi].Camera.dSizeX
    shr eax, 1
    mov Rct.left, eax
    mov Rct.right, eax
    Scaled 240
    sub Rct.left, eax
    add Rct.right, eax
    invoke WriteShadowText, xbx, pLabel, addr Rct, DT_LEFT or DT_TOP, dColor
    invoke WriteShadowText, xbx, pValue, addr Rct, DT_RIGHT or DT_TOP, dColor
    inc edi
  .endw
  FullRect 0
  Scaled 34
  sub Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  .if [xsi].bPad != FALSE
    invoke WriteShadowText, xbx, $OfsCStr("Controller: left stick or cross: choose and change    A: go    Start: fly"), \
                            addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
    Scaled 24
    sub Rct.bottom, eax
  .endif
  invoke WriteShadowText, xbx, $OfsCStr("Up, down: choose    Left, right: change    Enter: go    Or click with the mouse"), \
                          addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawHelp
; Purpose:    Write the page "How to fly".
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawHelp, uses xbx xdi xsi
  local Rct:RECT, dLine:DWORD, dColumn:DWORD, sdLeft:SDWORD, sdTop:SDWORD, dColor:DWORD, pText:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke SelectObject, xbx, [xsi].hHugeFont
  FullRect 24
  invoke WriteShadowText, xbx, $OfsCStr("How to fly"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)

  ;Table with four columns, 1040 wide
  invoke SelectObject, xbx, [xsi].hTextFont
  lea xdi, HelpTable
  mov dLine, 0
  .while dLine < HELP_LINES
    imul eax, dLine, 28                                 ;Distance of two lines
    add eax, 132                                        ;Upper edge of the table
    imul eax, [xsi].dUnit
    shr eax, 4
    mov sdTop, eax
    mov ecx, [xsi].Camera.dSizeX
    shr ecx, 1
    Scaled 520                                          ;Half of the table
    sub ecx, eax
    mov sdLeft, ecx
    mov dColumn, 0
    .while dColumn < 4
      mov dColor, $RGB(236, 238, 244)
      .if dLine == 0 || dColumn == 0
        mov dColor, $RGB(255, 206, 70)
      .endif
      FullRect 0
      m2m Rct.left, sdLeft, eax
      m2m Rct.top, sdTop, eax
      m2m pText, [xdi], xax
      .if pText != NULL
        invoke WriteShadowText, xbx, pText, addr Rct, DT_LEFT or DT_TOP, dColor
      .endif
      Scaled 260                                        ;Width of a column
      add sdLeft, eax
      add xdi, sizeof(POINTER)
      inc dColumn
    .endw
    inc dLine
  .endw

  lea xdi, HelpNotes
  mov dLine, 0
  .while dLine < HELP_NOTES
    imul eax, dLine, 27                                 ;Distance of two lines
    add eax, 476                                        ;Upper edge of the notes
    imul eax, [xsi].dUnit
    shr eax, 4
    mov sdTop, eax
    FullRect 0
    m2m Rct.top, sdTop, eax
    m2m pText, [xdi], xax
    invoke WriteShadowText, xbx, pText, addr Rct, DT_CENTER or DT_TOP, $RGB(200, 226, 255)
    add xdi, sizeof(POINTER)
    inc dLine
  .endw
  FullRect 0
  Scaled 34
  sub Rct.bottom, eax
  SelectHint pText, "Esc, Enter or click: close", "Button A, Esc, Enter or click: close"
  invoke WriteShadowText, xbx, pText, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawFinder
; Purpose:    Draw the markers of the airfields and the map.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawFinder, uses xsi
  SetObject xsi
  lea xax, [xsi].Camera
  mov [xsi].Finder.pCamera, xax
  m2m [xsi].Finder.hTextFont, [xsi].hTextFont, xax
  m2m [xsi].Finder.hMapFont, [xsi].hMapFont, xax
  cvtsi2ss xmm0, [xsi].dUnit
  mulss xmm0, $CReal4(0.0625)                           ;1/16
  movss [xsi].Finder.r4Unit, xmm0
  cvtsi2ss xmm0, [xsi].dMargin
  movss [xsi].Finder.r4Margin, xmm0
  OCall [xsi].Finder::FlightFinder.Prepare
  .if [xsi].Game.dState != STATE_CRASH
    OCall [xsi].Finder::FlightFinder.DrawMarkers, addr [xsi].Game
  .endif
  OCall [xsi].Finder::FlightFinder.DrawMap, addr [xsi].Game
  OCall [xsi].Finder::FlightFinder.Finish
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawHud
; Purpose:    Draw the stick of the mouse: a line from the middle to the pointer.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawHud, uses xbx xdi xsi
  local dWidth:DWORD, dHigh:DWORD, sdX:SDWORD, sdYIn:SDWORD, dCount:DWORD, sdPlaceX:SDWORD, sdPlaceY:SDWORD

  SetObject xsi
  .if [xsi].bMouseHeld != FALSE
    m2m sdPlaceX, [xsi].sdMouseX, eax
    m2m sdPlaceY, [xsi].sdMouseY, eax
    .if [xsi].bLook != FALSE                            ;The stick stays
      m2m sdPlaceX, [xsi].sdLookX, eax
      m2m sdPlaceY, [xsi].sdLookY, eax
    .endif
    Scaled 4
    mov dHigh, eax
    mov dCount, 0
    .while dCount <= 4
      mov eax, [xsi].Camera.dSizeX
      shr eax, 1
      mov ecx, sdPlaceX
      sub ecx, eax
      imul ecx, dCount
      sar ecx, 2                                        ;dCount quarters of the way
      add eax, ecx
      mov sdX, eax
      mov eax, [xsi].Camera.dSizeY
      shr eax, 1
      mov ecx, sdPlaceY
      sub ecx, eax
      imul ecx, dCount
      sar ecx, 2
      add eax, ecx
      mov sdYIn, eax
      mov eax, dHigh
      .if dCount == 4                                   ;Mark at the pointer
        lea eax, [2*eax + eax]
      .endif
      mov dWidth, eax
      shr eax, 1
      sub sdX, eax
      sub sdYIn, eax
      OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdYIn, dWidth, dWidth, 00FFCE46h ;Yellow
      inc dCount
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPicture
; Purpose:    Draw the view of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPicture, uses xbx xdi xsi
  local qBegin:QWORD, qEnd:QWORD, sdY:SDWORD, dWidth:DWORD, dHigh:DWORD, sdLeft:SDWORD, r4Step:REAL4
  local pCam:$ObjPtr(D3RasterCamera)

  SetObject xsi
  .if [xsi].Camera.pPixels == NULL
    ExitMethod
  .endif
  invoke QueryPerformanceCounter, addr qBegin
  m2m r4Step, [xsi].r4Time, eax
  OCall [xsi].Game::FlightGame.PlaceCamera, addr [xsi].Camera, r4Step
  lea xdi, [xsi].Camera
  .if [xsi].Small.pPixels != NULL                       ;The same view, smaller
    lea xdi, [xsi].Small
    VCopy [xdi].$Obj(D3RasterCamera).VectronX.Vt, [xsi].Camera.VectronX.Vt
    VCopy [xdi].$Obj(D3RasterCamera).VectronY.Vt, [xsi].Camera.VectronY.Vt
    VCopy [xdi].$Obj(D3RasterCamera).VectronZ.Vt, [xsi].Camera.VectronZ.Vt
    VCopy [xdi].$Obj(D3RasterCamera).Displacement, [xsi].Camera.Displacement
    m2m [xdi].$Obj(D3RasterCamera).r4ViewTan, [xsi].Camera.r4ViewTan, eax
  .endif
  mov pCam, xdi
  ;Clouds and their shadows move with the wind
  lea xbx, LandTheme
  for Item, <X, Z>
    fld [xsi].Game.WindMean.r4&Item
    fmul r4Step
    fadd [xsi].Clouds.Drift&Item
    fst [xsi].Clouds.Drift&Item
    fchs
    fld [xbx].LANDTHEME.Sun.r4&Item
    fdiv [xbx].LANDTHEME.Sun.r4Y
    fmul $CReal4(860.0)                                 ;;Lower side of the clouds above the mean ground [m]
    faddp st(1), st(0)
    fstp [xsi].Light.Cloud&Item
  endm
  OCall [xsi].Game::FlightGame.Draw, pCam
  OCall [xsi].Light::FlightLight.Prepare, pCam
  OCall [xsi].Game::FlightGame.CastShadow, addr [xsi].Light
  OCall [xsi].Light::FlightLight.FindTrees, pCam, addr [xsi].Land
  mov xdi, pCam
  OCall xdi::D3RasterCamera.EndScene
  OCall [xsi].Light::FlightLight.Draw, pCam, [xsi].Land.r4Clock
  OCall [xsi].Game::FlightGame.DrawSprites, pCam
  .if [xsi].Small.pPixels != NULL
    OCall [xsi].Light::FlightLight.Enlarge, addr [xsi].Small, addr [xsi].Camera
  .endif
  .if [xsi].Game.dView == VIEW_COCKPIT
    OCall [xsi].Cabin::FlightCabin.Prepare, addr [xsi].Camera, addr [xsi].Game.Plane.Pose
    OCall [xsi].Cabin::FlightCabin.Draw, addr [xsi].Light
    OCall [xsi].Panel::FlightPanel.Draw, addr [xsi].Camera, addr [xsi].Game.Plane
  .endif

  .if [xsi].bPause != FALSE || [xsi].dScreen != SCREEN_GAME
    OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00080818h ;Dark blue
    .if [xsi].bHelp != FALSE                            ;Darker, there is much to read
      OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00080818h
    .endif
  .else
    OCall xsi.DrawHud
    .if [xsi].bFinder != FALSE
      OCall xsi.DrawFinder
    .endif
  .endif

  .if [xsi].dScreen == SCREEN_MENU && [xsi].bHelp == FALSE  ;Bar of the selected line
    MenuLine [xsi].dRow
    mov sdY, eax
    Scaled 520                                          ;Size of the bar
    mov dWidth, eax
    Scaled 44
    mov dHigh, eax
    mov ecx, [xsi].Camera.dSizeX
    sub ecx, dWidth
    sar ecx, 1
    mov sdLeft, ecx
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdLeft, sdY, dWidth, dHigh, 00283050h ;Blue
  .endif
  invoke QueryPerformanceCounter, addr qEnd
  fild qEnd
  fild qBegin
  fsubp st(1), st(0)
  fild [xsi].qFrequency
  fdivp st(1), st(0)
  fmul r8Thousand
  fsub [xsi].r4RenderMs
  fmul r4Average
  fadd [xsi].r4RenderMs
  fstp [xsi].r4RenderMs
  OCall xsi.DrawInfo
  OCall xsi.AdaptSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawScore
; Purpose:    Write the points of the last landing.
; Arguments:  Arg1: Device context.
;             Arg2: Upper edge.
; Return:     Nothing.

Method Application.DrawScore, uses xbx xdi xsi, hDC:HDC, sdTop:SDWORD
  local cText[128]:CHR, Rct:RECT, dPart:DWORD, dHigh:DWORD, dWidth:DWORD, dWhole:DWORD, dTenth:DWORD, dField:DWORD, dBestOne:DWORD, pName:POINTER

  SetObject xsi
  mov xbx, hDC
  Tenth macro Value:req                                 ;;One digit behind the decimal point
    fld Value
    fabs
    fmul $CReal4(10.0)
    fistp dWhole
    mov eax, dWhole
    xor edx, edx
    mov ecx, 10
    div ecx
    mov dWhole, eax
    mov dTenth, edx
  endm

  mov xax, [xsi].Game.pField
  lea xcx, Airfields
  sub xax, xcx
  xor edx, edx
  mov ecx, sizeof AIRFIELD
  div ecx
  mov dField, eax
  mov ecx, eax
  lea xax, FieldNames
  m2m pName, [xax + sizeof(POINTER)*xcx], xdx
  m2m dBestOne, [xsi + 4*xcx].$Obj(Application).dBest, eax
  invoke SelectObject, xbx, [xsi].hBigFont
  FullRect 0
  m2m Rct.top, sdTop, eax
  .if [xsi].bRecord != FALSE
    invoke wsprintf, addr cText, $OfsCStr("%u of 100 points: your best landing here"), [xsi].Game.dPoints
  .else
    invoke wsprintf, addr cText, $OfsCStr("%u of 100 points. Best here: %u"), [xsi].Game.dPoints, dBestOne
  .endif
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)

  invoke SelectObject, xbx, [xsi].hTextFont
  Scaled 48
  add sdTop, eax
  Scaled 26                                             ;Distance of two lines
  mov dHigh, eax
  mov dPart, 0
  .while dPart < SCORE_PARTS
    mov eax, [xsi].Camera.dSizeX
    shr eax, 1
    mov Rct.left, eax
    mov Rct.right, eax
    Scaled 230                                          ;Half of the table
    sub Rct.left, eax
    add Rct.right, eax
    m2m Rct.top, sdTop, eax
    m2m Rct.bottom, [xsi].Camera.dSizeY, eax
    mov eax, dPart
    lea xcx, ScoreNames
    m2m pName, [xcx + sizeof(POINTER)*xax], xdx
    invoke WriteShadowText, xbx, pName, addr Rct, DT_LEFT or DT_TOP, $RGB(220, 226, 236)
    mov eax, dPart
    lea xcx, ScoreMost
    m2m dWhole, DWORD ptr [xcx + 4*xax], edx
    m2m dTenth, [xsi + 4*xax].$Obj(Application).Game.dScores, edx
    invoke wsprintf, addr cText, $OfsCStr("%u of %u"), dTenth, dWhole
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(255, 236, 190)
    .if dPart == SCORE_SOFT
      Tenth [xsi].Game.r4Sink
      invoke wsprintf, addr cText, $OfsCStr("%u.%u m/s down"), dWhole, dTenth
    .elseif dPart == SCORE_MIDDLE
      Tenth [xsi].Game.r4TouchSide
      invoke wsprintf, addr cText, $OfsCStr("%u.%u m beside it"), dWhole, dTenth
    .elseif dPart == SCORE_PLACE
      Tenth [xsi].Game.r4TouchOut
      c2m pName, $OfsCStr("behind"), xax
      .if SDWORD ptr [xsi].Game.r4TouchOut < 0          ;Sign of a REAL4
        c2m pName, $OfsCStr("before"), xax
      .endif
      invoke wsprintf, addr cText, $OfsCStr("%u m %s the lamps"), dWhole, pName
    .elseif dPart == SCORE_STRAIGHT
      Tenth [xsi].Game.r4TouchTurn
      invoke wsprintf, addr cText, $OfsCStr("%u.%u degrees"), dWhole, dTenth
    .else
      invoke wsprintf, addr cText, $OfsCStr("%u x bounced"), [xsi].Game.dBounces
    .endif
    Scaled 170                                          ;Second column
    add Rct.left, eax
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, $RGB(236, 238, 244)
    mov eax, dHigh
    add sdTop, eax
    inc dPart
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi
  SetObject xsi
  ACall xsi.Init
  OCall [xsi].Scene::D3Scene.Init, xsi
  for Item, <Camera, Small>
    OCall [xsi].Item::D3RasterCamera.Init, xsi
    m2z [xsi].Item.r4HeadB                              ;;No light at the camera
    m2z [xsi].Item.r4HeadG
    m2z [xsi].Item.r4HeadR
    m2z [xsi].Item.r4HeadK
    m2m [xsi].Item.r4Layer2, $CReal4(1.0e-6), eax       ;;Heights and materials, see SetMaterial
    m2z [xsi].Item.r4HazeEnd                            ;;FlightLight calculates the haze
    m2z [xsi].Item.dBackColor
  endm
  OCall [xsi].Light::FlightLight.Init, xsi
  OCall [xsi].Clouds::FlightCloud.Init, xsi
  lea xax, [xsi].Clouds
  mov [xsi].Light.pClouds, xax
  OCall [xsi].Land::FlightLand.Init, xsi
  OCall [xsi].Models::FlightModels.Init, xsi
  OCall [xsi].Cabin::FlightCabin.Init, xsi
  OCall [xsi].Panel::FlightPanel.Init, xsi
  OCall [xsi].Finder::FlightFinder.Init, xsi
  OCall [xsi].Game::FlightGame.Init, xsi, addr [xsi].Land, addr [xsi].Models, NULL
  lea xax, [xsi].Cabin
  mov [xsi].Game.pCabin, xax

  ;Textures
  xor ebx, ebx
  .while ebx < TEX_COUNT
    lea xax, TextureNames
    mov xdi, [xax + sizeof(POINTER)*xbx]
    invoke LightTexture, xdi
    mov [xsi + sizeof(POINTER)*xbx].$Obj(Application).Land.pTextures, xax
    .break .if [xsi + sizeof(POINTER)*xbx].$Obj(Application).Land.pTextures == NULL
    inc ebx
  .endw
  .if ebx != TEX_COUNT || [xsi].Land.pMemory == NULL || [xsi].Models.pData == NULL || [xsi].Land.pTreeData == NULL || [xsi].Game.pMasks == NULL || [xsi].Light.dReady == FALSE || [xsi].Cabin.bReady == FALSE
    invoke MessageBox, 0, $OfsCStr("The textures and shapes can not be loaded."), offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod                                          ;No window: Run returns immediately
  .endif
  m2m [xsi].Models.pTexture, [xsi].Land.pTextures[TEX_HULL*sizeof(POINTER)], xax

  OCall [xsi].Pad::XInputPad.Init, xsi, -1              ;The first controller. Works without one too
  OCall [xsi].Sound::SoundMixer.Init, xsi, offset SoundTable, SND_COUNT  ;Silent without an audio device
  mov [xsi].bReady, TRUE
  OCall xsi.ReadOptions
  OCall xsi.SetClouds
  OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter

  ;Window. Caption and menus in the colors of Windows
  invoke NeoCaptionFollow
  OCall [xsi].Game::FlightGame.SetWind, [xsi].dWind
  OCall [xsi].Game::FlightGame.Start, START_DEMO, [xsi].dField ;The first picture needs it
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szFlightApp, offset szAppTitle, APPSTYLE, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CLIENT_WIDTH, CLIENT_HEIGHT, NULL, NULL, hInstance, pSelf
  OCall xsi.SetMenuCaption, TRUE
  OCall [xsi].Menu::NeoMenu.Init, xsi, [xsi].hWnd, 0, 0, NULL, NULL, 0
  OCall xsi.ShowChecks
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT + NEO_CAPTION ;Now the DPI is known
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.KeepScore
; Purpose:    Store the points of a landing if they are the best ones of this airfield.
; Arguments:  None.
; Return:     Nothing.

Method Application.KeepScore, uses xsi
  SetObject xsi
  mov [xsi].Game.dNewScore, FALSE
  mov [xsi].bRecord, FALSE
  mov xax, [xsi].Game.pField
  lea xcx, Airfields
  sub xax, xcx
  xor edx, edx
  mov ecx, sizeof AIRFIELD
  div ecx
  mov ecx, [xsi].Game.dPoints
  .if ecx > [xsi + 4*xax].$Obj(Application).dBest
    mov [xsi + 4*xax].$Obj(Application).dBest, ecx
    mov [xsi].bRecord, TRUE
    OCall xsi.WriteOptions
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MakeFonts
; Purpose:    Create the fonts for the size of the picture.
; Arguments:  None.
; Return:     Nothing.

MakeFont macro Font:req, Size:req
  .if [xsi].Font != 0
    invoke DeleteObject, [xsi].Font
  .endif
  imul eax, [xsi].dUnit, Size
  sar eax, 4
  neg eax
  mov sdHeight, eax
  invoke CreateFont, sdHeight, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, \
                     CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, $OfsCStr("Segoe UI")
  mov [xsi].Font, xax
endm

Method Application.MakeFonts, uses xsi
  local sdHeight:SDWORD

  SetObject xsi
  invoke DpiGetForWindow, [xsi].hWnd
  mov [xsi].dMargin, $32($invoke(DpiScale, HUD_MARGIN, eax))
  invoke DpiTextUnit, [xsi].hWnd, [xsi].Camera.dSizeX, [xsi].Camera.dSizeY, MIN_WIDTH, MIN_HEIGHT
  .if eax != [xsi].dUnit || [xsi].hTextFont == 0
    mov [xsi].dUnit, eax
    invoke SelectObject, [xsi].Camera.hDC, $invoke(GetStockObject, SYSTEM_FONT) ;None of them is in use
    MakeFont hTextFont, 17                              ;Sizes at a picture height of 720
    MakeFont hMapFont, 13
    MakeFont hBigFont, 32
    MakeFont hHugeFont, 84
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextPicture
; Purpose:    Advance the game, draw a picture and show it.
; Arguments:  None.
; Return:     Nothing.

Method Application.NextPicture, uses xbx xsi
  local qNow:QWORD

  SetObject xsi
  invoke QueryPerformanceCounter, addr qNow
  fild qNow
  fild [xsi].qCounter
  fsubp st(1), st(0)
  fild [xsi].qFrequency
  fdivp st(1), st(0)
  fst [xsi].r4Time
  fmul r8Thousand
  fsub [xsi].r4StepMs
  fmul r4Average
  fadd [xsi].r4StepMs
  fstp [xsi].r4StepMs
  m2m DWORD ptr [xsi].qCounter[0], DWORD ptr qNow[0], eax
  m2m DWORD ptr [xsi].qCounter[4], DWORD ptr qNow[4], eax
  mov eax, [xsi].r4Time                                 ;Not negative: compare like integers
  .if eax > r4MaxStep                                   ;Continue without a jump after a pause
    m2m [xsi].r4Time, r4MaxStep, eax
  .endif
  .if $invoke(GetFocus) != [xsi].hWnd                   ;Without the focus no key would come
    invoke SetFocus, [xsi].hWnd
  .endif
  OCall [xsi].Pad::XInputPad.Read, [xsi].r4Time
  mov [xsi].bPad, eax
  .if eax != FALSE
    OCall xsi.ReadPad
    ;Any button, stick or trigger. ReadPad sends keys, so this comes after it
    PadInput
    .if eax != 0
      mov [xsi].bPadUsed, TRUE
    .endif
  .endif
  mov eax, [xsi].bPad
  and eax, [xsi].bPadUsed
  mov [xsi].bPadText, eax
  .if [xsi].Game.dState != STATE_CRASH
    mov [xsi].dFlyTick, $32($invoke(GetTickCount))
  .endif
  OCall xsi.UpdateMouse
  .if [xsi].bPause != FALSE
    m2z [xsi].r4Time
    OCall xsi.StopLoops
    OCall [xsi].Pad::XInputPad.StopRumble
  .else
    .if [xsi].dScreen == SCREEN_GAME
      OCall xsi.ReadKeys
      movss xmm0, [xsi].r4Flown
      addss xmm0, [xsi].r4Time
      movss [xsi].r4Flown, xmm0
    .endif
    OCall [xsi].Game::FlightGame.Update, [xsi].r4Time
    .if [xsi].Game.dNewScore != FALSE
      OCall xsi.KeepScore
    .endif
    OCall xsi.ShakePad
  .endif
  OCall xsi.DrawPicture
  mov xbx, $invoke(GetDC, [xsi].hWnd)
  .if xbx != 0
    OCall xsi.ShowPicture, xbx
    invoke ReleaseDC, [xsi].hWnd, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnActivate
; Purpose:    Event procedure for WM_ACTIVATE message. The game waits while another window is used.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if WORD ptr wParam != WA_INACTIVE
    inc eax
  .endif
  mov [xsi].bActive, eax
  .if eax == FALSE
    OCall xsi.ReleaseKeys                               ;The WM_KEYUP messages go elsewhere
    OCall xsi.UpdateMouse                               ;Set the pointer free
  .endif
  ACall xsi.OnActivate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

CheckOption macro Variable:req, Id:req                  ;;Change an option and its check mark
  xor [xsi].Variable, TRUE
  mov eax, [xsi].Variable
  shl eax, 3                                            ;MF_CHECKED = 8
  invoke CheckMenuItem, hAppMenu, Id, eax
endm

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(NeoAbout), hIcon:HICON, hAppMenu:HMENU

  SetObject xsi
  m2m hAppMenu, [xsi].Menu.hMenu, xax
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
    xor eax, eax

  .elseif ax == IDM_RESTART
    OCall xsi.StartGame
    xor eax, eax

  .elseif ax == IDM_HELP_PAGE
    OCall xsi.ToggleHelp
    xor eax, eax

  .elseif ax == IDM_PAUSE
    .if [xsi].bHelp != FALSE
      OCall xsi.ToggleHelp
    .elseif [xsi].dScreen == SCREEN_GAME
      CheckOption bPause, IDM_PAUSE
    .endif
    xor eax, eax

  .elseif ax == IDM_MENU
    OCall xsi.ShowMenu
    xor eax, eax

  .elseif ax == IDM_VIEW
    .if [xsi].dScreen == SCREEN_GAME && [xsi].Game.dState == STATE_FLY
      xor [xsi].Game.dView, 1                           ;VIEW_COCKPIT or VIEW_BEHIND
      mov [xsi].Game.bCamReset, TRUE
    .endif
    xor eax, eax

  .elseif ax == IDM_INVERT
    CheckOption bInvert, IDM_INVERT
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax == IDM_SOUND
    CheckOption bSoundOn, IDM_SOUND
    OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax == IDM_LEVEL || ax == IDM_LEVEL_LAST       ;Also during the flight
    movzx eax, ax
    sub eax, IDM_LEVEL
    xor eax, 1
    mov [xsi].bEasy, eax
    .if [xsi].dScreen == SCREEN_GAME && eax != [xsi].Game.Plane.bEasy
      mov [xsi].Game.Plane.bEasy, eax
      m2m [xsi].Game.Plane.r4HoldPitch, [xsi].Game.Plane.r4Pitch, eax
      m2m [xsi].Game.Plane.r4HoldRoll, [xsi].Game.Plane.r4Roll, eax
      m2m [xsi].Game.Plane.r4Auto, [xsi].Game.Plane.r4Elevator, eax
    .endif
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax >= IDM_PLACE && ax <= IDM_PLACE_LAST
    movzx eax, ax
    sub eax, IDM_PLACE
    mov [xsi].dPlace, eax
    OCall xsi.WriteOptions
    OCall xsi.StartGame
    xor eax, eax

  .elseif ax >= IDM_FIELD && ax <= IDM_FIELD_LAST       ;In a flight: go there
    movzx eax, ax
    sub eax, IDM_FIELD
    mov [xsi].dField, eax
    OCall xsi.WriteOptions
    .if [xsi].dScreen == SCREEN_GAME
      OCall xsi.StartGame
    .else
      OCall xsi.ShowField
    .endif
    xor eax, eax

  .elseif ax >= IDM_WIND && ax <= IDM_WIND_LAST
    movzx eax, ax
    sub eax, IDM_WIND
    mov [xsi].dWind, eax
    OCall [xsi].Game::FlightGame.SetWind, eax
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax >= IDM_CLOUDS && ax <= IDM_CLOUDS_LAST
    movzx eax, ax
    sub eax, IDM_CLOUDS
    mov [xsi].dClouds, eax
    OCall xsi.SetClouds
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax == IDM_INFO
    CheckOption bShowInfo, IDM_INFO
    xor eax, eax

  .elseif ax == IDM_FINDER
    CheckOption bFinder, IDM_FINDER
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax == IDM_FULL_SCREEN
    OCall xsi.ToggleFullScreen
    xor eax, eax

  .elseif ax == IDM_ABOUT
    OCall xsi.ReleaseKeys
    OCall xsi.StopLoops
    mov xbx, $New(Dlg::NeoAbout)
    mov hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
    OCall xbx::NeoAbout.Init, xsi, [xsi].hWnd, hIcon, offset szAboutText
    OCall xbx::NeoAbout.Show
    OCall xbx::NeoAbout.Done
    xor eax, eax

  .else
    invoke DefWindowProc, [xsi].hWnd, WM_COMMAND, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEnterMenu
; Purpose:    Event procedure for WM_ENTERMENULOOP message: the menu bar gets the keys.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnEnterMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ReleaseKeys
  mov [xsi].bMouse, FALSE
  OCall xsi.UpdateMouse                                 ;Set the pointer free
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnGetMinMaxInfo
; Purpose:    Event procedure for WM_GETMINMAXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnGetMinMaxInfo, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DpiMinSize, [xsi].hWnd, lParam, MIN_WIDTH, MIN_HEIGHT
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnIdle
; Purpose:    Draw one picture per screen refresh.
; Arguments:  Arg1: Number of times OnIdle was called since the last processed message.
; Return:     eax = Zero to stop getting more OnIdle calls.

Method Application.OnIdle, uses xsi, xCount:XWORD
  SetObject xsi
  .if [xsi].hWnd == 0 || [xsi].bActive == FALSE || $invoke(IsIconic, [xsi].hWnd) != FALSE
    OCall xsi.StopLoops
    OCall [xsi].Pad::XInputPad.StopRumble
    xor eax, eax                                        ;Wait for the next message
  .else
    movss xmm0, [xsi].r4RenderMs
    comiss xmm0, r4NoWait                               ;Too slow for each refresh: do not wait. That gives
    .if CARRY?                                          ;  more pictures than every second refresh
      invoke DwmFlush                                   ;Wait for the screen refresh
      .if eax != S_OK
        invoke Sleep, 10                                ;No desktop composition
      .endif
    .endif
    OCall xsi.NextPicture
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, BYTE ptr wParam
  mov [xsi + xbx].$Obj(Application).bKeys, TRUE
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  .if ebx == "A" && [xsi].bPadText != FALSE             ;The text on the screen names A: the key does it too
    mov ecx, DWORD ptr lParam
    .if !(ecx & 40000000h)                              ;Not a repetition
      .if [xsi].bHelp != FALSE
        mov ebx, VK_RETURN
      .elseif [xsi].dScreen == SCREEN_GAME
        .if [xsi].bPause != FALSE
          mov ebx, VK_ESCAPE
        .elseif [xsi].Game.dState == STATE_CRASH
          mov ebx, VK_RETURN
        .endif
      .endif
      .if ebx != "A"
        mov [xsi + "A"].$Obj(Application).bKeys, FALSE  ;It does not move the stick
      .endif
    .endif
  .endif
  .if [xsi].bHelp != FALSE                              ;The page closes with these keys
    mov ecx, DWORD ptr lParam
    .if !(ecx & 40000000h)                              ;Not a repetition
      .if ebx == VK_F1 || ebx == VK_ESCAPE || ebx == VK_RETURN
        OCall xsi.ToggleHelp
      .elseif ebx == VK_F11
        invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_FULL_SCREEN, 0
      .endif
    .endif
    jmp @@Exit
  .endif
  .if [xsi].dScreen == SCREEN_MENU
    .if ebx == VK_UP || ebx == "W"
      mov ecx, [xsi].dRow
      .if ecx == 0
        mov ecx, ROW_COUNT
      .endif
      dec ecx
      mov [xsi].dRow, ecx
      OCall [xsi].Sound::SoundMixer.Play, SND_SELECT, $CReal4(0.4), $CReal4(0.0), $CReal4(1.0)
      jmp @@Exit
    .elseif ebx == VK_DOWN || ebx == "S"
      mov ecx, [xsi].dRow
      inc ecx
      .if ecx == ROW_COUNT
        xor ecx, ecx
      .endif
      mov [xsi].dRow, ecx
      OCall [xsi].Sound::SoundMixer.Play, SND_SELECT, $CReal4(0.4), $CReal4(0.0), $CReal4(1.0)
      jmp @@Exit
    .elseif ebx == VK_LEFT || ebx == "A"
      OCall xsi.ChangeRow, -1
      jmp @@Exit
    .elseif ebx == VK_RIGHT || ebx == "D"
      OCall xsi.ChangeRow, 1
      jmp @@Exit
    .elseif ebx == VK_ESCAPE
      jmp @@Exit
    .elseif ebx == VK_RETURN
      mov ecx, DWORD ptr lParam
      .if !(ecx & 40000000h)                            ;Not a repetition
        .if [xsi].dRow == ROW_START
          invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_RESTART, 0
        .elseif [xsi].dRow == ROW_HELP
          OCall xsi.ToggleHelp
        .elseif [xsi].dRow == ROW_EXIT
          invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_EXIT, 0
        .else
          OCall xsi.ChangeRow, 1
        .endif
      .endif
      jmp @@Exit
    .endif
  .endif
  mov ecx, DWORD ptr lParam
  .if !(ecx & 40000000h)                                ;Not a repetition
    mov eax, ebx
    xor ebx, ebx
    .if eax == VK_F1
      mov ebx, IDM_HELP_PAGE
    .elseif eax == VK_F2
      mov ebx, IDM_RESTART
    .elseif eax == VK_F3
      mov ebx, IDM_INFO
    .elseif eax == VK_F4
      mov ebx, IDM_SOUND
    .elseif eax == VK_F7
      mov ebx, IDM_LEVEL
      add ebx, [xsi].bEasy                              ;The other one
    .elseif eax == VK_F11
      mov ebx, IDM_FULL_SCREEN
    .elseif eax == VK_ESCAPE
      mov ebx, IDM_PAUSE
    .elseif eax == VK_RETURN
      .if [xsi].bPause != FALSE
        mov ebx, IDM_MENU
      .elseif [xsi].Game.dState == STATE_CRASH
        mov ebx, IDM_RESTART
      .endif
    .elseif [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE
      .if eax == "C"
        mov ebx, IDM_VIEW
      .elseif eax == "M"
        mov ebx, IDM_FINDER
      .elseif eax == "F"
        .if [xsi].Game.Plane.dFlaps < 3
          inc [xsi].Game.Plane.dFlaps
        .endif
      .elseif eax == "V"
        .if [xsi].Game.Plane.dFlaps != 0
          dec [xsi].Game.Plane.dFlaps
        .endif
      .endif
    .endif
    .if ebx != 0
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, xbx, 0
    .endif
  .endif
@@Exit:
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(Application).bKeys, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButton
; Purpose:    Event procedure for WM_LBUTTONDOWN message: menu and brakes.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  .if [xsi].bHelp != FALSE
    OCall xsi.ToggleHelp
  .elseif [xsi].dScreen == SCREEN_MENU
    OCall xsi.RowAt, lParam
    .if eax != -1
      mov [xsi].dRow, eax
      OCall xsi.PadKey, VK_RETURN                       ;The same as the key
    .endif
  .elseif [xsi].dScreen == SCREEN_GAME
    .if [xsi].bPause != FALSE
      OCall xsi.PadKey, VK_ESCAPE
    .elseif [xsi].Game.dState == STATE_CRASH
      invoke GetTickCount                               ;The player may still be braking
      sub eax, [xsi].dFlyTick
      .if eax > CLICK_WAIT
        OCall xsi.PadKey, VK_RETURN
      .endif
    .else
      invoke SetCapture, [xsi].hWnd                     ;The release comes to this window in any case
      mov [xsi].bTrigger, TRUE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message: release the brakes.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bTrigger, FALSE
  .if [xsi].bLook == FALSE && $invoke(GetCapture) == [xsi].hWnd
    invoke ReleaseCapture
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      PictureTop
; Purpose:    Get the upper edge of the picture in the client area. It is below the caption.
; Arguments:  None.
; Return:     eax = Height of the caption with the menu, 0 in full screen.

PictureTop macro
  mov eax, [xsi].dCaptionHeight
  add eax, [xsi].dBarHeight
endm

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message: select a line of the menu or steer.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.
; Note:       The message also comes without a movement, for example after a change of the window.

Method Application.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  PictureTop
  movsx ecx, SWORD ptr lParam[2]
  sub ecx, eax                                          ;Place in the picture
  movsx eax, SWORD ptr lParam[0]
  xor ebx, ebx
  .if eax != [xsi].sdMouseX || ecx != [xsi].sdMouseY
    inc ebx
  .endif
  mov [xsi].sdMouseX, eax
  mov [xsi].sdMouseY, ecx
  .if SDWORD ptr ecx < 0 && [xsi].bMouse == FALSE       ;In the menu of the caption: no steering
    mov [xsi].sdRestX, eax
    mov [xsi].sdRestY, ecx
  .elseif ebx != FALSE
    .if [xsi].dScreen == SCREEN_MENU && [xsi].bHelp == FALSE
      OCall xsi.RowAt, lParam
      .if eax != -1
        mov [xsi].dRow, eax
      .endif
    .elseif [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE && [xsi].bMouse == FALSE && [xsi].bLook == FALSE
      mov eax, [xsi].sdMouseX
      sub eax, [xsi].sdRestX
      mov ecx, [xsi].sdMouseY
      sub ecx, [xsi].sdRestY
      imul eax, eax
      imul ecx, ecx
      add eax, ecx
      .if eax > MOUSE_WAKE*MOUSE_WAKE
        mov [xsi].bMouse, TRUE
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Paint
; Purpose:    Draw the area below the caption.
; Arguments:  Arg1: -> RECT of this area.
; Return:     Nothing.
; Note:       The new pictures of the game go directly to the window, see NextPicture.

Method Application.Paint, uses xsi, pRect:PRECT
  SetObject xsi
  OCall xsi.ShowPicture, [xsi].Canvas.hDC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButton
; Purpose:    Event procedure for WM_RBUTTONDOWN message: look around with the mouse.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE
    m2m [xsi].sdLookX, [xsi].sdMouseX, eax
    m2m [xsi].sdLookY, [xsi].sdMouseY, eax
    mov [xsi].bLook, TRUE
    invoke SetCapture, [xsi].hWnd                       ;The release comes to this window in any case
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButtonRelease
; Purpose:    Event procedure for WM_RBUTTONUP message: look ahead again.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButtonRelease, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if [xsi].bLook != FALSE
    mov [xsi].bLook, FALSE
    .if $invoke(GetCapture) == [xsi].hWnd
      invoke ReleaseCapture
    .endif
    m2m Pnt.x, [xsi].sdLookX, eax                       ;The stick is where it was
    m2m Pnt.y, [xsi].sdLookY, eax
    m2m [xsi].sdMouseX, Pnt.x, eax
    m2m [xsi].sdMouseY, Pnt.y, eax
    .if [xsi].bActive != FALSE
      PictureTop
      add Pnt.y, eax
      invoke ClientToScreen, [xsi].hWnd, addr Pnt
      invoke SetCursorPos, Pnt.x, Pnt.y
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message: no arrow as long as the mouse steers.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled.

Method Application.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  .if [xsi].bMouseHeld != FALSE && ax == HTCLIENT
    invoke SetCursor, 0
    mov eax, TRUE
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_SETCURSOR, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message: the window is on a monitor with another scaling
;             or the scaling was changed.
; Arguments:  Arg1: wParam, new DPI.
;             Arg2: lParam, -> RECT.
; Return:     xax = 0.

Method Application.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].bMouseHeld != FALSE                         ;UpdateMouse uses the new size
    mov [xsi].bMouseHeld, FALSE
    invoke ClipCursor, NULL
  .endif
  movzx eax, WORD ptr wParam
  mov [xsi].dDpi, eax                                   ;NeoWindow: height of the caption
  .if [xsi].bRestore == FALSE
    invoke DpiFollow, [xsi].hWnd, lParam, [xsi].bFullScreen
  .endif
  invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  OCall xsi.MakeFonts                                   ;The picture may still have the same size
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Layout
; Purpose:    Adapt the picture to the area below the caption. NeoWindow calls this after each change.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
  .if [xsi].bMouseHeld != FALSE                         ;UpdateMouse uses the new size
    mov [xsi].bMouseHeld, FALSE
    invoke ClipCursor, NULL
  .endif
  OCall xsi.GetWorkRect, addr Rct
  mov ebx, Rct.right
  mov edi, Rct.bottom
  sub edi, Rct.top
  .if SDWORD ptr ebx > 0 && SDWORD ptr edi > 0 && $invoke(IsIconic, [xsi].hWnd) == FALSE
    .if ebx != [xsi].Camera.dSizeX || edi != [xsi].Camera.dSizeY
      OCall [xsi].Camera::D3RasterCamera.SetSize, ebx, edi
      .if eax != FALSE
        OCall xsi.SetPart, [xsi].r4Part
        OCall xsi.MakeFonts
        OCall xsi.DrawPicture                           ;The window is never empty
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetPart
; Purpose:    Set the size of the calculated picture.
; Arguments:  Arg1: Part of the window, 0..1.
; Return:     Nothing.

Method Application.SetPart, uses xbx xdi xsi, r4New:REAL4
  SetObject xsi
  movss xmm0, r4New
  comiss xmm0, $CReal4(0.97)
  .if !CARRY?
    m2m [xsi].r4Part, r4MtOne, eax
    .if [xsi].Small.pPixels != NULL
      OCall [xsi].Small::D3RasterCamera.SetSize, 0, 0
    .endif
  .else
    movss [xsi].r4Part, xmm0
    cvtsi2ss xmm1, [xsi].Camera.dSizeX
    mulss xmm1, xmm0
    cvtss2si ebx, xmm1
    and ebx, not 3
    cvtsi2ss xmm1, [xsi].Camera.dSizeY
    mulss xmm1, xmm0
    cvtss2si edi, xmm1
    .if ebx >= 16 && edi >= 16
      OCall [xsi].Small::D3RasterCamera.SetSize, ebx, edi
    .else
      OCall [xsi].Small::D3RasterCamera.SetSize, 0, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnNeoCapColor
; Purpose:    Event procedure for WM_NEO_CAPCOLOR message: colors of the menu in the caption. NeoMenu asks
;             GetActiveWindow, but a window that is started in the background is active for its thread
;             and has the caption of an inactive window. So the menu takes the state of the caption.
; Arguments:  Arg1: NTC_xxx.
;             Arg2: Second message parameter.
; Return:     eax = COLORREF or 0FF000000h, zero = color of the theme.

Method Application.OnNeoCapColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .ifBitClr [xsi].dWndState, NWS_ACTIVE
    mov ecx, DWORD ptr wParam
    .if ecx == NTC_CAPTION
      mov eax, NTC_CAPTION_INACTIVE
    .elseif ecx == NTC_CAPTION_TEXT
      mov eax, NTC_CAPTION_DISABLED
    .endif
    .if eax != 0
      OCall xsi.GetColor, eax
      or eax, 0FF000000h                                ;Black is a color too
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSysCommand
; Purpose:    Event procedure for WM_SYSCOMMAND message: the full screen has no menu, so Alt does nothing.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSysCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  and eax, 0FFF0h                                       ;The lower 4 bits are used by Windows
  .if eax == SC_KEYMENU && [xsi].bFullScreen != FALSE
    xor eax, eax
  .else
    ACall xsi.OnSysCommand, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSysKeyUp
; Purpose:    Event procedure for WM_SYSKEYUP message: a key that is released while Alt is pressed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSysKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(Application).bKeys, FALSE
  .if (eax == VK_MENU || eax == VK_F10) && [xsi].bFullScreen == FALSE
    OCall xsi.OnEnterMenu, 0, 0                         ;NeoMenu waits for keys now, without WM_ENTERMENULOOP
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message: throttle.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE
    movsx eax, SWORD ptr wParam[2]
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(0.000416667)                    ;5 % for each step of 120
    addss xmm0, [xsi].Game.Plane.r4Throttle
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    minss xmm0, r4MtOne
    movss [xsi].Game.Plane.r4Throttle, xmm0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadMouse
; Purpose:    Use the mouse like a stick: the distance of the pointer from the middle of the picture.
; Arguments:  Arg1: -> REAL4, gets left -1 .. right 1.
;             Arg2: -> REAL4, gets down -1 .. up 1.
; Return:     Nothing.

MouseAxis macro Pointer_:req, SizeOfAxis:req, Target:req
  mov eax, [xsi].Pointer_
  mov ecx, [xsi].Camera.SizeOfAxis
  shr ecx, 1
  sub eax, ecx
  cvtsi2ss xmm0, eax
  cvtsi2ss xmm1, [xsi].Camera.dSizeY
  mulss xmm1, $CReal4(0.36)                             ;;Full effect at 36 % of the picture height
  divss xmm0, xmm1
  movss xmm2, xmm0
  andps xmm2, OWORD ptr Mt16Abs
  subss xmm2, $CReal4(0.05)                             ;;Nothing happens in the middle
  xorps xmm3, xmm3
  maxss xmm2, xmm3
  mulss xmm2, $CReal4(1.0526316)                        ;;1/(1 - 0.05)
  minss xmm2, r4MtOne
  movss xmm3, xmm2                                      ;;Fine near the middle: (v + v^2)/2
  mulss xmm3, xmm2
  addss xmm2, xmm3
  mulss xmm2, $CReal4(0.5)
  andps xmm0, OWORD ptr Mt16Sign
  orps xmm0, xmm2
  mov xax, Target
  movss REAL4 ptr [xax], xmm0
endm

Method Application.ReadMouse, uses xsi, pX:POINTER, pY:POINTER
  SetObject xsi
  .if [xsi].bLook == FALSE
    MouseAxis sdMouseX, dSizeX, pX
    MouseAxis sdMouseY, dSizeY, pY
  .else                                                 ;The mouse moves the head, the stick stays
    MouseAxis sdLookX, dSizeX, pX
    MouseAxis sdLookY, dSizeY, pY
  .endif
  xorps xmm0, OWORD ptr Mt16Sign                        ;Pixels count downwards
  movss REAL4 ptr [xax], xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadKeys
; Purpose:    Set the inputs of the plane.
; Arguments:  None.
; Return:     Nothing.

KeyDown macro Key1:req, Key2:req
  xor eax, eax
  .if [xsi].bKeys[Key1] != FALSE || [xsi].bKeys[Key2] != FALSE
    inc eax
  .endif
endm

KeyPair macro More1:req, More2:req, Less1:req, Less2:req ;;xmm0 = -1, 0 or 1
  KeyDown More1, More2
  mov ebx, eax
  KeyDown Less1, Less2
  sub ebx, eax
  cvtsi2ss xmm0, ebx
endm

PadPart macro Value:req                                 ;;Keyboard and controller work together
  movss xmm0, Value
  addss xmm0, r4Part
  minss xmm0, r4MtOne
  maxss xmm0, r4MtMinusOne
  movss Value, xmm0
endm

Method Application.ReadKeys, uses xbx xsi
  local r4X:REAL4, r4Y:REAL4, r4R:REAL4, r4Power:REAL4, r4Trim:REAL4, r4SeeX:REAL4, r4SeeY:REAL4, r4Part:REAL4, r4Brake:REAL4, r4Step:REAL4

  SetObject xsi
  m2m r4Step, [xsi].r4Time, eax
  KeyPair VK_RIGHT, "D", VK_LEFT, "A"
  movss r4X, xmm0
  KeyPair VK_UP, "W", VK_DOWN, "S"
  movss r4Y, xmm0
  KeyPair "E", "E", "Q", "Q"
  movss r4R, xmm0
  KeyPair VK_PRIOR, VK_ADD, VK_NEXT, VK_SUBTRACT
  movss r4Power, xmm0
  KeyPair VK_OEM_PLUS, VK_OEM_PLUS, VK_OEM_MINUS, VK_OEM_MINUS
  addss xmm0, r4Power
  movss r4Power, xmm0
  KeyPair VK_HOME, VK_HOME, VK_END, VK_END
  movss r4Trim, xmm0
  KeyPair "L", "L", "J", "J"
  mulss xmm0, $CReal4(1.35)                             ;Direction of the head [rad]
  movss r4SeeX, xmm0
  KeyPair "I", "I", "K", "K"
  mulss xmm0, $CReal4(0.55)
  movss r4SeeY, xmm0
  KeyDown VK_SPACE, "B"
  .if [xsi].bTrigger != FALSE
    mov eax, 1
  .endif
  cvtsi2ss xmm0, eax
  movss r4Brake, xmm0

  mov eax, r4X                                          ;Integers: 0.0 is 0
  or eax, r4Y
  mov ecx, eax
  .if [xsi].bPad != FALSE
    PadInput
    or ecx, eax
  .endif
  .if ecx != 0                                          ;A steering key or the controller: the mouse has to move again
    mov [xsi].bMouse, FALSE
    m2m [xsi].sdRestX, [xsi].sdMouseX, eax
    m2m [xsi].sdRestY, [xsi].sdMouseY, eax
  .endif
  ;A key moves the stick within some tenths of a second
  Toward [xsi].r4KeyX, r4X, $CReal4(7.0), r4Step
  Toward [xsi].r4KeyY, r4Y, $CReal4(7.0), r4Step
  Toward [xsi].r4KeyR, r4R, $CReal4(7.0), r4Step
  m2m r4X, [xsi].r4KeyX, eax
  m2m r4Y, [xsi].r4KeyY, eax
  m2m r4R, [xsi].r4KeyR, eax
  .if [xsi].bMouse != FALSE
    OCall xsi.ReadMouse, addr r4X, addr r4Y
  .endif
  .if [xsi].bLook != FALSE                              ;Right button: 4 rad per picture height
    mov eax, [xsi].sdMouseX
    sub eax, [xsi].sdLookX
    cvtsi2ss xmm0, eax
    cvtsi2ss xmm1, [xsi].Camera.dSizeY
    movss xmm2, $CReal4(4.0)
    divss xmm2, xmm1
    mulss xmm0, xmm2
    movss r4SeeX, xmm0
    mov eax, [xsi].sdLookY
    sub eax, [xsi].sdMouseY
    cvtsi2ss xmm0, eax
    mulss xmm0, xmm2
    movss r4SeeY, xmm0
  .endif

  .if [xsi].bPad != FALSE
    m2m r4Part, [xsi].Pad.State.r4LX, eax
    PadPart r4X
    m2m r4Part, [xsi].Pad.State.r4LY, eax
    PadPart r4Y
    movss xmm0, [xsi].Pad.State.r4RT
    subss xmm0, [xsi].Pad.State.r4LT
    movss r4Part, xmm0
    PadPart r4Power
    mov ecx, [xsi].Pad.State.dButtons
    xorps xmm0, xmm0
    .if ecx & XINPUT_GAMEPAD_RIGHT_SHOULDER
      addss xmm0, r4MtOne
    .endif
    .if ecx & XINPUT_GAMEPAD_LEFT_SHOULDER
      subss xmm0, r4MtOne
    .endif
    movss r4Part, xmm0
    PadPart r4R
    xorps xmm0, xmm0
    .if ecx & XINPUT_GAMEPAD_DPAD_UP
      addss xmm0, r4MtOne
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_DOWN
      subss xmm0, r4MtOne
    .endif
    movss r4Part, xmm0
    PadPart r4Trim
    .if ecx & XINPUT_GAMEPAD_A
      m2m r4Brake, r4MtOne, eax
    .endif
    movss xmm0, [xsi].Pad.State.r4RX
    mulss xmm0, $CReal4(1.6)
    addss xmm0, r4SeeX
    movss r4SeeX, xmm0
    movss xmm0, [xsi].Pad.State.r4RY
    mulss xmm0, $CReal4(0.7)
    addss xmm0, r4SeeY
    movss r4SeeY, xmm0
  .endif

  m2m [xsi].Game.Plane.r4InX, r4X, eax
  m2m [xsi].Game.Plane.r4InR, r4R, eax
  m2m [xsi].Game.Plane.r4Brake, r4Brake, eax
  movss xmm0, r4Y
  .if [xsi].bInvert != FALSE
    xorps xmm0, OWORD ptr Mt16Sign
  .endif
  movss [xsi].Game.Plane.r4InY, xmm0
  movss xmm0, r4Power
  mulss xmm0, $CReal4(0.55)                             ;The whole way in 1.8 s
  mulss xmm0, r4Step
  addss xmm0, [xsi].Game.Plane.r4Throttle
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, r4MtOne
  movss [xsi].Game.Plane.r4Throttle, xmm0
  movss xmm0, r4Trim
  mulss xmm0, $CReal4(0.25)
  mulss xmm0, r4Step
  addss xmm0, [xsi].Game.Plane.r4Trim
  maxss xmm0, r4MtMinusOne
  minss xmm0, r4MtOne
  movss [xsi].Game.Plane.r4Trim, xmm0
  movss xmm0, r4SeeX
  maxss xmm0, $CReal4(-2.4)                             ;The neck does not turn farther
  minss xmm0, $CReal4(2.4)
  movss r4SeeX, xmm0
  movss xmm0, r4SeeY
  maxss xmm0, $CReal4(-0.9)
  minss xmm0, $CReal4(0.9)
  movss r4SeeY, xmm0
  Toward [xsi].Game.r4LookX, r4SeeX, $CReal4(9.0), r4Step
  Toward [xsi].Game.r4LookY, r4SeeY, $CReal4(9.0), r4Step
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PadKey
; Purpose:    Press and release a key for a button of the game controller.
; Arguments:  Arg1: Virtual key code.
; Return:     Nothing.

Method Application.PadKey, uses xbx xsi, dKey:DWORD
  SetObject xsi
  mov ebx, dKey
  invoke SendMessage, [xsi].hWnd, WM_KEYDOWN, xbx, 1
  invoke SendMessage, [xsi].hWnd, WM_KEYUP, xbx, 1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadPad
; Purpose:    Buttons of the game controller that act once per press. They do the same as keys.
; Arguments:  None.
; Return:     Nothing.

PAD_UP              equ   1
PAD_DOWN            equ   2
PAD_LEFT            equ   4
PAD_RIGHT           equ   8

StickSide macro Bit1:req, Bit2:req                      ;;Bit1: positive side
  comiss xmm0, $CReal4(0.45)
  .if !CARRY?
    or ebx, Bit1
  .endif
  comiss xmm0, $CReal4(-0.45)                           ;;The stick has to be moved almost half way
  .if CARRY?
    or ebx, Bit2
  .endif
endm

Method Application.ReadPad, uses xbx xdi xsi
  local dButton:DWORD, dScreenNow:DWORD

  SetObject xsi
  m2m dButton, [xsi].Pad.State.dPressed, eax
  m2m dScreenNow, [xsi].dScreen, eax

  ;The stick chooses once per movement
  xor ebx, ebx
  movss xmm0, [xsi].Pad.State.r4LY
  StickSide PAD_UP, PAD_DOWN
  movss xmm0, [xsi].Pad.State.r4LX
  StickSide PAD_RIGHT, PAD_LEFT
  mov edi, [xsi].dPadStick
  mov [xsi].dPadStick, ebx
  not edi
  and edi, ebx

  xor ebx, ebx                                          ;Key
  .if [xsi].bHelp != FALSE
    .if dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_B or XINPUT_GAMEPAD_START or XINPUT_GAMEPAD_BACK)
      mov ebx, VK_ESCAPE
    .endif
  .elseif (dButton & XINPUT_GAMEPAD_BACK)
    mov ebx, VK_F1
  .elseif dScreenNow != SCREEN_GAME
    .if (dButton & XINPUT_GAMEPAD_DPAD_UP) || (edi & PAD_UP)
      mov ebx, VK_UP
    .elseif (dButton & XINPUT_GAMEPAD_DPAD_DOWN) || (edi & PAD_DOWN)
      mov ebx, VK_DOWN
    .elseif (dButton & XINPUT_GAMEPAD_DPAD_LEFT) || (edi & PAD_LEFT)
      mov ebx, VK_LEFT
    .elseif (dButton & XINPUT_GAMEPAD_DPAD_RIGHT) || (edi & PAD_RIGHT)
      mov ebx, VK_RIGHT
    .elseif dButton & XINPUT_GAMEPAD_A
      mov ebx, VK_RETURN
    .elseif dButton & XINPUT_GAMEPAD_B
      mov ebx, VK_ESCAPE
    .elseif dButton & XINPUT_GAMEPAD_START
      mov ebx, VK_RETURN
      .if dScreenNow == SCREEN_MENU
        mov ebx, VK_F2
      .endif
    .endif
  .elseif [xsi].bPause != FALSE
    .if dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_START)
      mov ebx, VK_ESCAPE
    .elseif dButton & XINPUT_GAMEPAD_B
      mov ebx, VK_RETURN
    .elseif dButton & XINPUT_GAMEPAD_Y
      mov ebx, VK_F2
    .endif
  .else
    .if dButton & XINPUT_GAMEPAD_START
      mov ebx, VK_ESCAPE
    .elseif [xsi].Game.dState == STATE_CRASH
      .if dButton & XINPUT_GAMEPAD_A
        mov ebx, VK_RETURN
      .endif
    .elseif dButton & XINPUT_GAMEPAD_B
      mov ebx, "C"
    .elseif dButton & XINPUT_GAMEPAD_X
      mov ebx, "F"
    .elseif dButton & XINPUT_GAMEPAD_Y
      mov ebx, "V"
    .elseif dButton & (XINPUT_GAMEPAD_DPAD_LEFT or XINPUT_GAMEPAD_DPAD_RIGHT)
      mov ebx, "M"
    .endif
  .endif
  .if ebx != 0
    OCall xsi.PadKey, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShakePad
; Purpose:    Vibration of the game controller after a touch of the ground.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShakePad, uses xsi
  SetObject xsi
  .if [xsi].bPad != FALSE && [xsi].dScreen == SCREEN_GAME
    movss xmm0, [xsi].Game.Plane.r4HitGear
    comiss xmm0, $CReal4(0.5)                           ;[m/s]
    .if !CARRY?
      OCall [xsi].Pad::XInputPad.Rumble, $CReal4(0.4), $CReal4(0.4)
    .endif
    .if [xsi].Game.dState == STATE_CRASH && [xsi].dWasState == STATE_FLY
      OCall [xsi].Pad::XInputPad.Rumble, $CReal4(0.9), $CReal4(0.7)
    .endif
  .endif
  m2m [xsi].dWasState, [xsi].Game.dState, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReleaseKeys
; Purpose:    Forget all pressed keys and stop the vibration. No picture may come for a while.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReleaseKeys, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].bKeys, 256                 ;256 = size of bKeys
  mov [xsi].bTrigger, FALSE
  mov [xsi].bLook, FALSE
  OCall [xsi].Pad::XInputPad.StopRumble
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RowAt
; Purpose:    Find the line of the menu at a place.
; Arguments:  Arg1: Place in the client area, lParam of the mouse messages.
; Return:     eax = Number of the line or -1.

Method Application.RowAt, uses xbx xdi xsi, lParam:LPARAM
  SetObject xsi
  movsx ebx, SWORD ptr lParam[0]
  mov ecx, [xsi].Camera.dSizeX
  shr ecx, 1
  sub ebx, ecx                                          ;Distance from the middle
  .if SDWORD ptr ebx < 0
    neg ebx
  .endif
  Scaled 260                                            ;Half of the bar
  .if ebx > eax
    mov eax, -1
    ExitMethod
  .endif
  movsx ebx, SWORD ptr lParam[2]
  PictureTop
  sub ebx, eax                                          ;Place in the picture
  xor edi, edi
  .while edi < ROW_COUNT
    MenuLine edi
    mov ecx, ebx
    sub ecx, eax
    Scaled 44
    .if ecx < eax                                       ;Not signed: false above the line too
      mov eax, edi
      ExitMethod
    .endif
    inc edi
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowPicture
; Purpose:    Copy the picture to the window.
; Arguments:  Arg1: Device context of the window.
; Return:     Nothing.

Method Application.ShowPicture, uses xsi, hDC:HDC
  local sdTop:SDWORD

  SetObject xsi
  .if [xsi].Camera.pPixels != NULL
    PictureTop
    mov sdTop, eax
    invoke BitBlt, hDC, 0, sdTop, [xsi].Camera.dSizeX, [xsi].Camera.dSizeY, [xsi].Camera.hDC, 0, 0, SRCCOPY
    invoke GdiFlush                                     ;The next picture is drawn without GDI
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChangeRow
; Purpose:    Change the value of the selected line of the menu.
; Arguments:  Arg1: -1 or 1.
; Return:     Nothing.

ChangeOption macro Variable:req, Id:req                 ;;One of 4 values
  mov eax, [xsi].Variable
  add eax, sdStep
  and eax, 3
  add eax, Id
  invoke SendMessage, [xsi].hWnd, WM_COMMAND, xax, 0
endm

Method Application.ChangeRow, uses xsi, sdStep:SDWORD
  SetObject xsi
  .if [xsi].dRow == ROW_PLACE                           ;Two values: both directions are the same
    xor [xsi].dPlace, 1
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
  .elseif [xsi].dRow == ROW_FIELD
    ChangeOption dField, IDM_FIELD
  .elseif [xsi].dRow == ROW_WIND
    ChangeOption dWind, IDM_WIND
  .elseif [xsi].dRow == ROW_CLOUDS
    ChangeOption dClouds, IDM_CLOUDS
  .elseif [xsi].dRow == ROW_LEVEL
    xor [xsi].bEasy, 1
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
  .elseif [xsi].dRow == ROW_INVERT
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_INVERT, 0
  .elseif [xsi].dRow == ROW_SOUND
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_SOUND, 0
  .else
    ExitMethod
  .endif
  OCall [xsi].Sound::SoundMixer.Play, SND_SELECT, $CReal4(0.4), $CReal4(0.0), $CReal4(1.2)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowChecks
; Purpose:    Show the state in the menu bar.
; Arguments:  None.
; Return:     Nothing.

CheckRadio macro Variable:req, Id:req                   ;;One of 4 values
  mov eax, [xsi].Variable
  add eax, Id
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, Id, Id + 3, dItem, MF_BYCOMMAND
endm

Method Application.ShowChecks, uses xbx xsi
  local dItem:DWORD

  SetObject xsi
  mov xbx, [xsi].Menu.hMenu
  mov eax, [xsi].bEasy
  xor eax, 1
  add eax, IDM_LEVEL
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_LEVEL, IDM_LEVEL_LAST, dItem, MF_BYCOMMAND
  mov eax, [xsi].dPlace
  add eax, IDM_PLACE
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_PLACE, IDM_PLACE_LAST, dItem, MF_BYCOMMAND
  for Item, <<dField, IDM_FIELD>, <dWind, IDM_WIND>, <dClouds, IDM_CLOUDS>>
    CheckRadio Item
  endm
  mov eax, [xsi].bPause
  shl eax, 3                                            ;MF_CHECKED = 8
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_PAUSE, dItem
  mov eax, [xsi].bInvert
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_INVERT, dItem
  mov eax, [xsi].bSoundOn
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_SOUND, dItem
  mov eax, [xsi].bFinder
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_FINDER, dItem
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowField
; Purpose:    Show the chosen airfield behind the menu.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowField, uses xsi
  SetObject xsi
  mov [xsi].Game.Plane.bEasy, TRUE                      ;The circle needs the help
  OCall [xsi].Game::FlightGame.Start, START_DEMO, [xsi].dField
  OCall xsi.ShowChecks
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowMenu
; Purpose:    Show the menu. The plane flies a circle in the background.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowMenu, uses xsi
  SetObject xsi
  mov [xsi].dScreen, SCREEN_MENU
  mov [xsi].dRow, ROW_START
  mov [xsi].bHelp, FALSE
  mov [xsi].bHelpPause, FALSE
  mov [xsi].bPause, FALSE
  mov [xsi].Game.pSound, NULL
  OCall xsi.StopLoops
  OCall xsi.ShowField
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetClouds
; Purpose:    Calculate the chosen clouds and their shadows.
; Arguments:  None.
; Return:     Nothing.

Method Application.SetClouds, uses xsi
  local pTable:POINTER

  SetObject xsi
  mov xcx, [xsi].Light.pDetail
  add xcx, DETAIL_ROW*DETAIL_ROW                        ;Second table: shadows of the clouds
  mov pTable, xcx
  OCall [xsi].Clouds::FlightCloud.Choose, [xsi].dClouds, pTable
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartGame
; Purpose:    Start a new flight.
; Arguments:  None.
; Return:     Nothing.

Method Application.StartGame, uses xsi
  SetObject xsi
  mov [xsi].dScreen, SCREEN_GAME
  mov [xsi].dRow, ROW_START
  mov [xsi].bHelp, FALSE
  mov [xsi].bHelpPause, FALSE
  mov [xsi].bMouse, FALSE                               ;Fly straight on until the mouse is moved
  mov [xsi].bTrigger, FALSE
  m2m [xsi].sdRestX, [xsi].sdMouseX, eax
  m2m [xsi].sdRestY, [xsi].sdMouseY, eax
  mov [xsi].bLook, FALSE
  m2z [xsi].r4Flown
  m2z [xsi].r4KeyX
  m2z [xsi].r4KeyY
  m2z [xsi].r4KeyR
  mov [xsi].bPause, FALSE
  m2m [xsi].Game.Plane.bEasy, [xsi].bEasy, eax
  lea xax, [xsi].Sound
  mov [xsi].Game.pSound, xax
  OCall [xsi].Game::FlightGame.Start, [xsi].dPlace, [xsi].dField
  OCall xsi.ShowChecks
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StopLoops
; Purpose:    Switch the sounds of the engines off.
; Arguments:  None.
; Return:     Nothing.

Method Application.StopLoops, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .while ebx < SNDM_LOOPS
    OCall [xsi].Sound::SoundMixer.PlayLoop, ebx, SND_ENGINE, $CReal4(0.0), $CReal4(0.0), $CReal4(1.0)
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Startup
; Purpose:    Register the object class with the OS.
; Arguments:  None.
; Return:     Nothing.

Method Application.Startup
  local WC:WNDCLASSEX

  mov WC.cbSize, sizeof WNDCLASSEX
  mov WC.style, CLSSTYLE
  m2m WC.lpfnWndProc, $MethodAddr(Application.WndProc), xax
  m2z WC.cbClsExtra
  m2z WC.cbWndExtra
  m2m WC.hInstance, hInstance, xax
  m2z WC.hbrBackground
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax         ;NeoMenu takes it
  c2m WC.lpszClassName, offset szFlightApp, xax
  mov WC.hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  m2z WC.hIconSm

  invoke RegisterClassEx, addr WC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ToggleFullScreen
; Purpose:    Switch between the window and the full screen.
; Arguments:  None.
; Return:     Nothing.

Method Application.ToggleFullScreen, uses xbx xsi
  local Mi:MONITORINFO, sdWidth:SDWORD, sdHeight:SDWORD, hMonitor:HANDLE

  SetObject xsi
  mov xbx, [xsi].hWnd
  .if [xsi].bFullScreen == FALSE
    ;Remember the window, then remove frame and caption
    mov [xsi].Placement.length_, sizeof WINDOWPLACEMENT
    invoke GetWindowPlacement, xbx, addr [xsi].Placement
    mov [xsi].dSavedDpi, $32($invoke(DpiGetForWindow, xbx))
    invoke GetWindowLongPtr, xbx, GWL_STYLE
    mov [xsi].xSavedStyle, xax
    mov hMonitor, $invoke(MonitorFromWindow, xbx, MONITOR_DEFAULTTONEAREST)
    mov Mi.cbSize, sizeof MONITORINFO
    invoke GetMonitorInfo, hMonitor, addr Mi
    mov eax, Mi.rcMonitor.right
    sub eax, Mi.rcMonitor.left
    mov sdWidth, eax
    mov eax, Mi.rcMonitor.bottom
    sub eax, Mi.rcMonitor.top
    mov sdHeight, eax
    mov [xsi].bFullScreen, TRUE
    ;No caption: the picture gets the whole window
    BitClr [xsi].dWndState, NWS_FRAME
    mov [xsi].Menu.dClientBar, FALSE
    m2z [xsi].dCaptionHeight
    m2z [xsi].dBarHeight
    invoke MemZero, addr [xsi].MenuRect, sizeof RECT
    mov eax, DWORD ptr [xsi].xSavedStyle                ;Upper half of xax = 0
    and eax, not WS_OVERLAPPEDWINDOW
    or eax, WS_POPUP
    invoke SetWindowLongPtr, xbx, GWL_STYLE, xax
    invoke SetWindowPos, xbx, HWND_TOP, Mi.rcMonitor.left, Mi.rcMonitor.top, sdWidth, sdHeight, \
                         SWP_FRAMECHANGED or SWP_NOOWNERZORDER
  .else
    mov [xsi].bFullScreen, FALSE
    invoke SetWindowLongPtr, xbx, GWL_STYLE, [xsi].xSavedStyle
    BitSet [xsi].dWndState, NWS_FRAME
    mov [xsi].Menu.dClientBar, TRUE
    mov [xsi].bRestore, TRUE
    invoke DpiRestoreWindow, xbx, addr [xsi].Placement, [xsi].dSavedDpi
    mov [xsi].bRestore, FALSE
    invoke SetWindowPos, xbx, NULL, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                         SWP_NOOWNERZORDER or SWP_FRAMECHANGED
  .endif
  OCall xsi.OnNeoLayout, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ToggleHelp
; Purpose:    Show or close the page "How to fly". The game waits as long as it is shown.
; Arguments:  None.
; Return:     Nothing.

Method Application.ToggleHelp, uses xsi
  SetObject xsi
  xor [xsi].bHelp, TRUE
  .if [xsi].bHelp != FALSE
    .if [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE
      mov [xsi].bPause, TRUE
      mov [xsi].bHelpPause, TRUE
    .endif
  .elseif [xsi].bHelpPause != FALSE
    mov [xsi].bPause, FALSE
    mov [xsi].bHelpPause, FALSE
  .endif
  OCall xsi.ShowChecks
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UpdateMouse
; Purpose:    As long as the mouse steers the pointer is hidden and can not leave the window.
; Arguments:  None.
; Return:     Nothing.

Method Application.UpdateMouse, uses xbx xsi
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  .if [xsi].bMouse != FALSE && [xsi].bActive != FALSE && [xsi].bPause == FALSE
    .if [xsi].dScreen == SCREEN_GAME
      inc ebx
    .endif
  .endif
  .if ebx != [xsi].bMouseHeld
    mov [xsi].bMouseHeld, ebx
    .if ebx != FALSE
      OCall xsi.GetWorkRect, addr Rct                   ;Without the caption
      invoke MapWindowPoints, [xsi].hWnd, HWND_DESKTOP, addr Rct, 2
      invoke ClipCursor, addr Rct
      invoke SetCursor, 0
    .else
      invoke ClipCursor, NULL
      invoke SetCursor, $invoke(LoadCursor, 0, IDC_ARROW)
    .endif
  .endif
MethodEnd
; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadOptions
; Purpose:    Read the options of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadOptions, uses xbx xsi
  local cPath[MAX_PATH + 32]:CHR, cName[16]:CHR

  SetObject xsi
  invoke FlightFilePath, addr cPath
  for Item, <bEasy, bInvert, bSoundOn, bFinder, dPlace>
    invoke GetPrivateProfileInt, $OfsCStr("Options"), $OfsCStr("&Item"), [xsi].Item, addr cPath
    .if eax > 1
      mov eax, 1
    .endif
    mov [xsi].Item, eax
  endm
  for Item, <dField, dWind, dClouds>
    invoke GetPrivateProfileInt, $OfsCStr("Options"), $OfsCStr("&Item"), [xsi].Item, addr cPath
    and eax, 3                                          ;;4 values
    mov [xsi].Item, eax
  endm
  xor ebx, ebx
  .while ebx < AIRFIELD_COUNT
    invoke wsprintf, addr cName, $OfsCStr("dBest%u"), ebx
    invoke GetPrivateProfileInt, $OfsCStr("Landings"), addr cName, 0, addr cPath
    .if eax > 100
      xor eax, eax
    .endif
    mov [xsi + 4*xbx].$Obj(Application).dBest, eax
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WriteOptions
; Purpose:    Store the options of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.WriteOptions, uses xbx xsi
  local cPath[MAX_PATH + 32]:CHR, cValue[8]:CHR, cName[16]:CHR

  SetObject xsi
  invoke FlightFilePath, addr cPath
  for Item, <bEasy, bInvert, bSoundOn, bFinder, dPlace, dField, dWind, dClouds>
    invoke wsprintf, addr cValue, $OfsCStr("%u"), [xsi].Item
    invoke WritePrivateProfileString, $OfsCStr("Options"), $OfsCStr("&Item"), addr cValue, addr cPath
  endm
  xor ebx, ebx
  .while ebx < AIRFIELD_COUNT
    .if [xsi + 4*xbx].$Obj(Application).dBest != 0
      invoke wsprintf, addr cName, $OfsCStr("dBest%u"), ebx
      invoke wsprintf, addr cValue, $OfsCStr("%u"), [xsi + 4*xbx].$Obj(Application).dBest
      invoke WritePrivateProfileString, $OfsCStr("Landings"), addr cName, addr cValue, addr cPath
    .endif
    inc ebx
  .endw
MethodEnd
