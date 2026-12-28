; ==================================================================================================
; Title:      MemView3D_Main.inc
; Author:     G. Friedrich
; Version:    See MemView3D.asm
; Purpose:    ObjAsm MemView3D Application: window, inputs, camera, signs and list of the blocks.
; Notes:      - The other program is only read, see MemView3D_Scan.inc.
;             - A new picture is only drawn when something moves or changes.
; ==================================================================================================


CLSSTYLE            equ   CS_DBLCLKS
APPSTYLE            equ   WS_OVERLAPPEDWINDOW
APPEXSTYLE          equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH        equ   1280                          ;Sizes in pixels at 96 DPI
CLIENT_HEIGHT       equ   720
MIN_WIDTH           equ   760                           ;Smallest window
MIN_HEIGHT          equ   420
MARGIN              equ   16
PIXEL_COUNT         equ   41                            ;Distances that $Px can scale: 0 to 40

SCREEN_START        equ   0                             ;List of the programs
SCREEN_LAND         equ   1

HELP_COUNT          equ   18
BUTTON_COUNT        equ   6                             ;Buttons in the upper bar
PART_COUNT          equ   20                            ;Places of the upper bar that can be clicked
LIST_WIDTH          equ   350                           ;At a picture height of 720 pixels
LIST_TOP            equ   166                           ;First line
LIST_LINE           equ   24
UPPER_BAR           equ   62
LOWER_BAR           equ   30
START_TOP           equ   206                           ;First line of the start screen
START_LINE          equ   30
START_READ          equ   2000                          ;Time between two lists of the programs [ms]

;Colors of the texts and panels, see Application.SetColors
MEMCOLORS struc
  dPanel        DWORD     ?                             ;00RRGGBBh, for FillBox: background
  dEdge         DWORD     ?                             ;Border of the panels
  dLine         DWORD     ?                             ;Chosen line or button
  dHover        DWORD     ?                             ;Line or button below the pointer
  dFocus        DWORD     ?                             ;Border of the active field, bars
  dSignBack   DWORD     ?                             ;Signs of the lanes
  dSignEdge_   DWORD     ?
  dSignMark     DWORD     ?                             ;Border of the sign below the pointer
  dBright       DWORD     ?                             ;00BBGGRRh, for GDI: texts
  dNormal       DWORD     ?
  dSoft         DWORD     ?
  dGold         DWORD     ?
  dLineText     DWORD     ?                             ;On dLine
  dHoverText    DWORD     ?                             ;On dHover
  dAlert        DWORD     ?                             ;Messages
  dTitle        DWORD     ?                             ;Start screen
  dPlain        DWORD     ?
MEMCOLORS ends

SCREENPART struc
  Place         RECT      {}
  dAction       DWORD     ?                             ;IDM_xxx
  dUnused       DWORD     ?
SCREENPART ends

SCREENBUTTON struc
  pText         POINTER   ?
  xCommand      XWORD     ?
SCREENBUTTON ends

CStr szMemApp, "OAC_MemView3D"

;Distance in pixels at 96 DPI, adapted to the DPI of the window. A variable, so it can be used like one
$Px macro Pixels:req
  exitm <[xsi].dPixels[(Pixels)*sizeof(DWORD)]>
endm

Object Application, ApplicationID, SdiApp               ;Single Document Interface App.
  StaticMethod      ChooseLane
  RedefineMethod    Done
  StaticMethod      DrawInfo
  StaticMethod      DrawHelp
  StaticMethod      DrawHover
  StaticMethod      DrawLegend
  StaticMethod      DrawList
  StaticMethod      DrawNote,     POINTER, DWORD, SDWORD, HFONT, DWORD
  StaticMethod      DrawPanel,    SDWORD, SDWORD, SDWORD, SDWORD, DWORD
  StaticMethod      DrawPart,     POINTER, POINTER, DWORD, DWORD, DWORD
  StaticMethod      DrawPicture
  StaticMethod      DrawSigns
  StaticMethod      DrawSquare,   SDWORD, SDWORD, DWORD, DWORD
  StaticMethod      DrawStart
  StaticMethod      DrawTimes
  StaticMethod      DrawUpperBar
  RedefineMethod    Init
  StaticMethod      ListAt,       SDWORD, SDWORD
  StaticMethod      MakeFonts
  StaticMethod      NextPicture
  RedefineMethod    OnGetMinMaxInfo, WPARAM, LPARAM
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnLButtonUp,  WPARAM, LPARAM
  RedefineMethod    OnMouseMove,  WPARAM, LPARAM
  RedefineMethod    OnSize,       WPARAM, LPARAM
  RedefineMethod    OnSettingChange,  WPARAM, LPARAM
  RedefineMethod    OnSysColorChange, WPARAM, LPARAM
  StaticMethod      OpenProgram,  DWORD
  StaticMethod      Overview,     DWORD
  StaticMethod      PlaceCamera
  StaticMethod      Project,      REAL4, REAL4, REAL4, POINTER
  StaticMethod      ReadContrast
  StaticMethod      ReadKeys
  StaticMethod      ReadPrograms
  StaticMethod      ReleaseKeys
  StaticMethod      Say,          POINTER
  StaticMethod      SetColors
  StaticMethod      Shade,        SDWORD, SDWORD, SDWORD, SDWORD, DWORD
  StaticMethod      ShowChecks
  StaticMethod      ShowPicture,  HDC
  StaticMethod      ShowStart
  StaticMethod      StartLines
  StaticMethod      StartRowAt,   SDWORD, SDWORD
  StaticMethod      StartStep,    SDWORD
  StaticMethod      Startup
  StaticMethod      ToggleFullScreen
  StaticMethod      UpdateHover
  StaticMethod      UseRow
  StaticMethod      Zoom,         REAL4, DWORD

  VirtualEvent      OnActivate,   WM_ACTIVATE
  VirtualEvent      OnChar,       WM_CHAR
  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnDpiChanged, WM_DPICHANGED
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButtonDown, WM_LBUTTONDOWN
  VirtualEvent      OnMouseWheel, WM_MOUSEWHEEL
  VirtualEvent      OnPaint,      WM_PAINT
  VirtualEvent      OnRButtonDown, WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,  WM_RBUTTONUP
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP

  Embed     Scene,  D3Scene                             ;D3Engine objects of the application
  Embed     Camera, D3RasterCamera
  Embed     Programs, MemList
  Embed     Scan,   MemScan
  Embed     Land,   MemLand

  DefineVariable    bReady,       DWORD,    FALSE       ;Everything is loaded
  DefineVariable    r4Time,       REAL4,    0.0         ;Time step of this picture [s]
  DefineVariable    qCounter,     QWORD,    0
  DefineVariable    qFrequency,   QWORD,    1
  DefineVariable    r4RenderMs,   REAL4,    0.0         ;Average time to draw a picture
  DefineVariable    bActive,      DWORD,    FALSE
  DefineVariable    bDirty,       DWORD,    TRUE        ;A new picture is needed
  DefineVariable    dPictures,    DWORD,    0
  DefineVariable    bFullScreen,  DWORD,    FALSE
  DefineVariable    bShowInfo,    DWORD,    FALSE
  DefineVariable    bShowHelp,    DWORD,    FALSE
  DefineVariable    bShowList,    DWORD,    FALSE
  DefineVariable    dScreen,      DWORD,    SCREEN_START
  DefineVariable    dReadTick,    DWORD,    0           ;Time of the last sample or list of the programs
  DefineVariable    cProgram,     CHR,      64 dup(0)   ;Name of the program that is shown
  DefineVariable    cFind,        CHR,      LIST_FIND_CHARS + 2 dup(0)
  DefineVariable    dRowPid,      DWORD,    0           ;Chosen line of the start screen
  DefineVariable    sdRow,        SDWORD,   0
  DefineVariable    sdRowTop,     SDWORD,   0           ;First visible line

  DefineVariable    Focus,        D3Vector, {}          ;The camera looks at this point
  DefineVariable    r4Dist,       REAL4,    1000.0      ;  from this distance [m]
  DefineVariable    r4Yaw,        REAL4,    0.0         ;  and direction [rad]
  DefineVariable    r4Pitch,      REAL4,    0.8         ;Down is positive
  DefineVariable    GoalFocus,    D3Vector, {}
  DefineVariable    r4GoalDist,   REAL4,    1000.0
  DefineVariable    r4GoalYaw,    REAL4,    0.0
  DefineVariable    r4GoalPitch,  REAL4,    0.8
  DefineVariable    r4Follow,     REAL4,    9.0         ;Speed of the camera [1/s]
  DefineVariable    bMoving,      DWORD,    FALSE
  DefineVariable    bOverview,    DWORD,    FALSE       ;The camera was not moved since Overview

  DefineVariable    sdMouseX,     SDWORD,   0
  DefineVariable    sdMouseY,     SDWORD,   0
  DefineVariable    sdDownX,      SDWORD,   0
  DefineVariable    sdDownY,      SDWORD,   0
  DefineVariable    dDrag,        DWORD,    0           ;MK_LBUTTON or MK_RBUTTON
  DefineVariable    bDragged,     DWORD,    FALSE       ;The mouse was moved with the button down
  DefineVariable    dSigns,       DWORD,    0           ;Signs of the last picture, for the mouse
  DefineVariable    SignRects,    RECT,     LANE_COUNT dup({})
  DefineVariable    SignLanes,    DWORD,    LANE_COUNT dup(0)
  DefineVariable    dParts,       DWORD,    0           ;Places of the upper bar, for the mouse
  DefineVariable    Parts,        SCREENPART, PART_COUNT dup({})
  DefineVariable    dPartHover,   DWORD,    0           ;Action below the pointer, 0 = none
  DefineVariable    dPartDown,    DWORD,    0           ;Action where the button was pressed

  DefineVariable    pMessage,     POINTER,  NULL
  DefineVariable    r4Message,    REAL4,    0.0         ;Time to show it [s]

  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    dPixels,      DWORD,    PIXEL_COUNT dup(0) ;0 to 40 pixels in the DPI of the window, see $Px
  DefineVariable    Colors,       MEMCOLORS, {}
  DefineVariable    bContrast,    DWORD,    FALSE       ;High contrast
  DefineVariable    bWinContrast, DWORD,    FALSE       ;Windows uses a high contrast theme
  DefineVariable    hTextFont,    HFONT,    0
  DefineVariable    hBigFont,     HFONT,    0
  DefineVariable    hHugeFont,    HFONT,    0
  DefineVariable    hSavedMenu,   HMENU,    0
  DefineVariable    xSavedStyle,  XWORD,    0
  DefineVariable    Placement,    WINDOWPLACEMENT,  {}
  DefineVariable    dSavedDpi,    DWORD,    96          ;DPI that belongs to Placement
  DefineVariable    bRestore,     DWORD,    FALSE       ;The window gets the old place back
  DefineVariable    bKeys,        BYTE,     256 dup(FALSE)
ObjectEnd

.const
NormalColors      MEMCOLORS  {00141A26h, 00344460h, 00304A70h, 00263550h, 0060A0F0h, 00203252h, 004C6A98h, \
                              00FFD66Eh, 00FFFFFFh, 00EEE4DEh, 00CCBCB0h, 006ED6FFh, 006ED6FFh, 00FFFFFFh, \
                              0088B0FFh, 0046CEFFh, 00F4EAE6h}
;High contrast without a theme of Windows: black and white, yellow for important texts
ContrastColors    MEMCOLORS  {00000000h, 00FFFFFFh, 00FFFFFFh, 000046A0h, 00FFFF00h, 00000000h, 00FFFFFFh, \
                              00FFFF00h, 00FFFFFFh, 00FFFFFFh, 00FFFFFFh, 0000FFFFh, 00000000h, 00FFFFFFh, \
                              0000FFFFh, 0000FFFFh, 00FFFFFFh}

r4MaxStep         REAL4     0.05                        ;Longest time step of a picture [s]
r4Average         REAL4     0.1
r8Thousand        REAL8     1000.0
r4NoWait          REAL4     13.0                        ;Slower pictures do not wait for the screen [ms]
r4ViewTangent     REAL4     0.55                        ;Half of the view angle, vertical: 29 degrees

CStr szTexPlain,  "TEX_PLAIN"
CStr szKind0,     "Heaps"
CStr szKind1,     "Private blocks"
CStr szKind2,     "Stacks"
CStr szKind3,     "Shared memory"
CStr szKind4,     "Mapped files"
CStr szKind5,     "Programs and DLLs"
CStr szKind6,     "Becomes larger"
CStr szHelp0,     "The landscape"
CStr szHelp1,     "Front edge|The present, the past is behind it"
CStr szHelp2,     "Height|Size of the memory in use"
CStr szHelp3,     "Red sign|Grows all the time: perhaps a leak"
CStr szHelp4,     "Yellow line|The mark, changes are measured from there"
CStr szHelp5,     "Mouse"
CStr szHelp6,     "Click on a ridge or sign|List of its blocks"
CStr szHelp7,     "Wheel|Closer, farther away"
CStr szHelp8,     "Left button, move|Move the landscape"
CStr szHelp9,     "Right button, move|Turn and tilt"
CStr szHelp10,    "Keyboard"
CStr szHelp11,    "M|Set the mark to the present"
CStr szHelp12,    "G|Height = size or growth since the mark"
CStr szHelp13,    "L|List of the blocks"
CStr szHelp14,    "Arrows, W A S D, Q E|Fly and turn, faster with Shift"
CStr szHelp15,    "Home|See everything"
CStr szHelp16,    "H, F11|High contrast, full screen"
CStr szHelp17,    "Backspace|Choose another program"
CStr szButton0,   "Programs"
CStr szButton1,   "Overview"
CStr szButton2,   "Set mark"
CStr szButton3,   "Show growth"
CStr szButton4,   "Blocks"
CStr szButton5,   "Help"
CStr szNow,       "now"
align @WordSize
TextureNames      POINTER   offset szTexPlain
KindNames         POINTER   offset szKind0, offset szKind1, offset szKind2, offset szKind3
                  POINTER   offset szKind4, offset szKind5, offset szKind6
HelpLines         POINTER   offset szHelp0, offset szHelp1, offset szHelp2, offset szHelp3, offset szHelp4
                  POINTER   offset szHelp5, offset szHelp6, offset szHelp7, offset szHelp8, offset szHelp9
                  POINTER   offset szHelp10, offset szHelp11, offset szHelp12, offset szHelp13, offset szHelp14
                  POINTER   offset szHelp15, offset szHelp16, offset szHelp17
Buttons           SCREENBUTTON  {offset szButton0, IDM_START}
                  SCREENBUTTON  {offset szButton1, IDM_OVERVIEW}
                  SCREENBUTTON  {offset szButton2, IDM_MARK}
                  SCREENBUTTON  {offset szButton3, IDM_GROW}
                  SCREENBUTTON  {offset szButton4, IDM_LIST}
                  SCREENBUTTON  {offset szButton5, IDM_KEYS}

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  FormatCount
; Purpose:    Write a number with groups of 3 digits.
; Arguments:  Arg1: Number.
;             Arg2: -> Buffer, 16 characters.
; Return:     Nothing.

FormatCount proc uses xbx xdi, dValue:DWORD, pBuffer:POINTER
  local cText[16]:CHR, dDigits:DWORD

  invoke wsprintf, addr cText, $OfsCStr("%u"), dValue
  mov dDigits, eax
  mov xdi, pBuffer
  xor ebx, ebx
  .while ebx < dDigits
    .if ebx != 0
      mov eax, dDigits
      sub eax, ebx
      xor edx, edx
      mov ecx, 3
      div ecx
      .if edx == 0
        mov CHR ptr [xdi], " "
        add xdi, sizeof CHR
      .endif
    .endif
    mov ax, cText[sizeof(CHR)*xbx]
    mov CHR ptr [xdi], ax
    add xdi, sizeof CHR
    inc ebx
  .endw
  mov CHR ptr [xdi], 0
  ret
FormatCount endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatReal
; Purpose:    Write a size like the Explorer does.
; Arguments:  Arg1: Size.
;             Arg2: -> Buffer, 40 characters.
;             Arg3: TRUE = with the sign, for a difference.
; Return:     Nothing.

FormatReal proc uses xbx, r4Value:REAL4, pBuffer:POINTER, bSign:DWORD
  local qValue:QWORD

  mov xbx, pBuffer
  .if bSign != FALSE
    mov CHR ptr [xbx], "+"
    .if r4Value & 80000000h                             ;Negative
      mov CHR ptr [xbx], 2212h                          ;Minus
    .elseif r4Value == 0
      mov CHR ptr [xbx], 00B1h                          ;Plus and minus
    .endif
    add xbx, sizeof CHR
  .endif
  and r4Value, 7FFFFFFFh
  fld r4Value
  fistp qValue
if TARGET_BITNESS eq 64
  invoke StrFormatByteSizeW, qValue, xbx, 32
else
  push 32
  push ebx
  push DWORD ptr qValue[4]
  push DWORD ptr qValue[0]
  call StrFormatByteSizeW
endif
  ret
FormatReal endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatTime
; Purpose:    Write a duration.
; Arguments:  Arg1: Duration [ms].
;             Arg2: -> Buffer, 32 characters.
; Return:     Nothing.

FormatTime proc uses xbx xdi, dTime:DWORD, pBuffer:POINTER
  mov eax, dTime
  add eax, 500                                          ;Round
  xor edx, edx
  mov ecx, 1000
  div ecx
  .if eax < 60
    invoke wsprintf, pBuffer, $OfsCStr("%u s"), eax
  .else
    xor edx, edx
    mov ecx, 60
    div ecx
    mov ebx, eax                                        ;[min]
    mov edi, edx                                        ;[s]
    .if ebx < 60
      .if edi == 0
        invoke wsprintf, pBuffer, $OfsCStr("%u min"), ebx
      .else
        invoke wsprintf, pBuffer, $OfsCStr("%u min %u s"), ebx, edi
      .endif
    .else
      mov eax, ebx
      xor edx, edx
      mov ecx, 60
      div ecx
      mov ebx, eax                                      ;[h]
      mov edi, edx                                      ;[min]
      .if edi == 0
        invoke wsprintf, pBuffer, $OfsCStr("%u h"), ebx
      .else
        invoke wsprintf, pBuffer, $OfsCStr("%u h %u min"), ebx, edi
      .endif
    .endif
  .endif
  ret
FormatTime endp

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteLine
; Purpose:    Write a line of text.
; Arguments:  Arg1: Device context.
;             Arg2: -> Text.
;             Arg3: -> RECT.
;             Arg4: DT_xxx.
;             Arg5: Color.
; Return:     Nothing.

WriteLine proc hDC:HDC, pText:POINTER, pRect:POINTER, dFormat:DWORD, dColor:DWORD
  or dFormat, DT_SINGLELINE or DT_NOPREFIX
  invoke SetTextColor, hDC, dColor
  invoke DrawText, hDC, pText, -1, pRect, dFormat
  ret
WriteLine endp

.data
dTextBack         DWORD     -1                          ;Background of these texts, 00BBGGRRh. -1 = shadow
.code
; --------------------------------------------------------------------------------------------------
; Procedure:  WriteShadowText
; Purpose:    Write a line of text with a dark shadow. High contrast: on a background.
; Arguments:  See WriteLine.
; Return:     Nothing.

WriteShadowText proc uses xbx, hDC:HDC, pText:POINTER, pRect:POINTER, dFormat:DWORD, dColor:DWORD
  local Rct:RECT

  .if dTextBack != -1
    invoke SetBkColor, hDC, dTextBack
    invoke SetBkMode, hDC, OPAQUE
    invoke WriteLine, hDC, pText, pRect, dFormat, dColor
    invoke SetBkMode, hDC, TRANSPARENT
    ret
  .endif
  mov xbx, pRect
  s2s Rct, RECT ptr [xbx], xmm0, xmm1, xax, xcx
  invoke OffsetRect, addr Rct, 1, 1
  invoke WriteLine, hDC, pText, addr Rct, dFormat, $RGB(0, 0, 0)
  invoke WriteLine, hDC, pText, pRect, dFormat, dColor
  ret
WriteShadowText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TextWidth
; Purpose:    Measure a line of text.
; Arguments:  Arg1: Device context with the font.
;             Arg2: -> Text.
; Return:     eax = width in pixels.

TextWidth proc hDC:HDC, pText:POINTER
  local szExtent:POINT, dChars:DWORD

  mov dChars, $32($invoke(lstrlen, pText))
  invoke GetTextExtentPoint32, hDC, pText, dChars, addr szExtent
  mov eax, szExtent.x
  ret
TextWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  PackColor
; Purpose:    Convert a color of the landscape for FillBox.
; Arguments:  Arg1: -> LANDCOLOR.
; Return:     eax = 00RRGGBBh.

PackColor proc pColor:POINTER
  mov xcx, pColor
  xor edx, edx
  for Item, <r4Red, r4Green, r4Blue>
    movss xmm0, [xcx].LANDCOLOR.Item
    mulss xmm0, $CReal4(255.0)                          ;Color 0..1 to 0..255
    cvtss2si eax, xmm0
    shl edx, 8
    or edx, eax
  endm
  mov eax, edx
  ret
PackColor endp

; --------------------------------------------------------------------------------------------------
; Macros:     Scaled, FullRect, Box
; Purpose:    Scaled: eax = distance, adapted to the size of the picture (720 pixels: unchanged).
;             FullRect: set Rct to the whole picture, below the given edge.
;             Box: fill a rectangle of the picture. The GDI output must be flushed before.

Scaled macro Value:req
  imul eax, [xsi].dUnit, Value
  shr eax, 4
endm

FullRect macro Top_:req
  m2m Rct.left, $Px(MARGIN), eax
  mov eax, [xsi].Camera.dSizeX
  sub eax, Rct.left
  mov Rct.right, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, $Px(10)                                           ;;Distance to the lower edge
  mov Rct.bottom, eax
  Scaled Top_
  mov Rct.top, eax
endm

Box macro X:req, Y:req, CX_:req, CY_:req, Color:req
  OCall [xsi].Camera::D3RasterCamera.FillBox, X, Y, CX_, CY_, Color
endm

; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChooseLane
; Purpose:    Make the list of the blocks. If no lane is chosen, take the one that grows fastest, or the
;             largest one.
; Arguments:  None.
; Return:     Nothing.

Method Application.ChooseLane, uses xbx xsi
  local dBest:DWORD, r4Best:REAL4

  SetObject xsi
  .if [xsi].Land.dChosen == -1
    mov dBest, 0
    m2m r4Best, $CReal4(-1.0), eax
    lea xbx, [xsi].Scan.Lanes
    xor ecx, ecx
    .while ecx < LANE_COUNT
      movss xmm0, [xbx].MEMLANE.r4Bytes
      .if [xbx].MEMLANE.bSteady != FALSE
        movss xmm0, [xbx].MEMLANE.r4Rate
        addss xmm0, $CReal4(1.0e15)                     ;Before all that do not grow
      .endif
      comiss xmm0, r4Best
      .if !CARRY? && !ZERO?
        movss r4Best, xmm0
        mov dBest, ecx
      .endif
      add xbx, sizeof MEMLANE
      inc ecx
    .endw
    m2m [xsi].Land.dChosen, dBest, eax
  .endif
  OCall [xsi].Scan::MemScan.MakeList, [xsi].Land.dChosen
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  for Item, <hTextFont, hBigFont, hHugeFont>
    .if [xsi].Item != 0
      invoke DeleteObject, [xsi].Item
    .endif
  endm
  .if [xsi].bFullScreen != FALSE && [xsi].hSavedMenu != 0
    invoke DestroyMenu, [xsi].hSavedMenu                ;Not attached to the window
  .endif
  OCall [xsi].Land::MemLand.Done
  OCall [xsi].Scan::MemScan.Done
  OCall [xsi].Programs::MemList.Done
  OCall [xsi].Camera::D3RasterCamera.Done
  OCall [xsi].Scene::D3Scene.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawInfo
; Purpose:    Write all texts of the picture.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawInfo, uses xbx xsi
  local cText[400]:CHR, Rct:RECT, dMs10:DWORD, dTenth:DWORD, dHigh:DWORD, dRegions:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke SetBkMode, xbx, TRANSPARENT
  .if [xsi].dScreen == SCREEN_START
    OCall xsi.DrawStart
  .else
    .if [xsi].bShowHelp == FALSE
      OCall xsi.DrawTimes
      OCall xsi.DrawSigns
    .endif
    OCall xsi.DrawUpperBar
    OCall xsi.DrawLegend
    .if [xsi].bShowList != FALSE && [xsi].bShowHelp == FALSE
      OCall xsi.DrawList
    .endif
    .if [xsi].bShowHelp != FALSE
      OCall xsi.DrawHelp
    .else
      OCall xsi.DrawHover
    .endif
  .endif

  .if [xsi].r4Message != 0 && [xsi].pMessage != NULL
    Scaled 126
    .if [xsi].dScreen == SCREEN_START
      Scaled 112
    .endif
    mov dHigh, eax
    OCall xsi.DrawNote, [xsi].pMessage, TRUE, dHigh, [xsi].hBigFont, [xsi].Colors.dAlert
  .endif
  .if [xsi].bShowInfo != FALSE
    invoke SelectObject, xbx, [xsi].hTextFont
    FullRect 70
    fld [xsi].r4RenderMs
    fmul $CReal4(10.0)
    fistp dMs10
    mov eax, dMs10
    xor edx, edx
    mov ecx, 10
    div ecx
    mov dMs10, eax
    mov dTenth, edx
    invoke wsprintf, addr cText, $OfsCStr("%u.%u ms, %u triangles, %u threads, picture %u. Scan: %u us, %u blocks, %u rows, samples per row: %u"), \
                     dMs10, dTenth, [xsi].Camera.dTriCount, [xsi].Camera.dThreads, [xsi].dPictures, \
                     [xsi].Scan.dScanUs, [xsi].Scan.dBlocks, [xsi].Scan.dRows, [xsi].Scan.dStride
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, [xsi].Colors.dBright
  .endif
  invoke GdiFlush                                       ;The next picture is drawn without GDI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawHelp
; Purpose:    Show the keys. A line of HelpLines without "|" is the title of a group.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawHelp, uses xbx xdi xsi
  local Rct:RECT, dWidth:DWORD, dHigh:DWORD, sdLeft:SDWORD, sdTop:SDWORD, cText[64]:CHR, sdLine:SDWORD, pHelpText:POINTER
  local sdRight:SDWORD, sdY:SDWORD, dRule:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  Scaled 640
  mov dWidth, eax
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, eax
  sar ecx, 1
  mov sdLeft, ecx
  add ecx, eax
  mov sdRight, ecx
  Scaled 28
  mov sdLine, eax
  Scaled 632
  mov dHigh, eax
  Scaled UPPER_BAR + LOWER_BAR
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  .if SDWORD ptr ecx < dHigh                            ;Small window: the lines are closer together
    mov dHigh, ecx
    Scaled 32                                           ;8 more for each of the 3 titles and for the upper edge
    sub ecx, eax
    mov eax, ecx
    xor edx, edx
    mov ecx, HELP_COUNT
    div ecx
    mov sdLine, eax
  .endif
  ;In the middle between the bars
  Scaled UPPER_BAR - LOWER_BAR
  add eax, [xsi].Camera.dSizeY
  sub eax, dHigh
  sar eax, 1
  mov sdTop, eax
  invoke GdiFlush
  OCall xsi.DrawPanel, sdLeft, sdTop, dWidth, dHigh, [xsi].Colors.dEdge
  Scaled 28
  add sdLeft, eax
  sub sdRight, eax
  shl eax, 1
  sub dWidth, eax
  mov eax, sdTop
  mov Rct.top, eax
  Scaled 8
  add Rct.top, eax
  xor edi, edi
  .while edi < HELP_COUNT
    lea xax, HelpLines
    mov xcx, [xax + sizeof(POINTER)*xdi]
    xor eax, eax
    lea xdx, cText
    .while CHR ptr [xcx] != "|" && CHR ptr [xcx] != 0
      mov ax, CHR ptr [xcx]
      mov CHR ptr [xdx], ax
      add xcx, sizeof CHR
      add xdx, sizeof CHR
    .endw
    mov CHR ptr [xdx], 0
    mov pHelpText, NULL
    .if CHR ptr [xcx] != 0
      add xcx, sizeof CHR
      mov pHelpText, xcx
    .endif
    m2m Rct.left, sdLeft, eax
    m2m Rct.right, sdRight, eax
    mov eax, Rct.top
    add eax, sdLine
    mov Rct.bottom, eax
    .if pHelpText == NULL                               ;Title with a line below it
      Scaled 8
      add Rct.bottom, eax
      invoke SelectObject, xbx, [xsi].hBigFont
      invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dGold
      invoke TextWidth, xbx, addr cText
      add eax, $Px(14)                                       ;Gap between the title and the line
      add Rct.left, eax
      sub eax, dWidth
      neg eax
      mov dRule, eax
      mov eax, Rct.top
      add eax, Rct.bottom
      shr eax, 1
      inc eax                                           ;Middle of the small letters
      mov sdY, eax
      invoke GdiFlush
      Box Rct.left, sdY, dRule, 1, [xsi].Colors.dEdge
    .else
      invoke SelectObject, xbx, [xsi].hTextFont
      invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dBright
      Scaled 230
      add Rct.left, eax
      invoke WriteLine, xbx, pHelpText, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dSoft
    .endif
    m2m Rct.top, Rct.bottom, eax
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawHover
; Purpose:    Describe the ridge below the pointer at this time.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawHover, uses xbx xdi xsi
  local cTitle[320]:CHR, cDetail[320]:CHR, cMore[320]:CHR, Rct:RECT, sdX:SDWORD, sdY:SDWORD, dWidth:DWORD, dHigh:DWORD
  local dBig:DWORD, dSmall:DWORD, dGap:DWORD, dColor:DWORD, dInner:DWORD, cSize[40]:CHR, cTime[40]:CHR, dRow:DWORD, r4Diff:REAL4, dAge:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  mov edi, [xsi].Land.dHover
  .if edi >= LANE_COUNT || [xsi].dDrag != 0             ;-1 = none
    ExitMethod
  .endif
  OCall [xsi].Scan::MemScan.LaneName, edi, addr cTitle
  imul eax, edi, sizeof MEMLANE
  lea xdi, [xsi].Scan.Lanes
  add xdi, xax                                          ;-> MEMLANE
  mov eax, [xsi].Land.dHoverRow
  .if eax >= [xsi].Scan.dRows
    xor eax, eax
  .endif
  mov dRow, eax
  mov ecx, [xsi].Scan.dTicks[0]
  sub ecx, [xsi + 4*xax].$Obj(Application).Scan.dTicks
  mov dAge, ecx
  movss xmm0, [xdi + 4*xax].MEMLANE.r4Bytes
  subss xmm0, [xdi].MEMLANE.r4Mark
  movss r4Diff, xmm0
  mov ecx, dRow                                         ;Not eax: used for addr
  invoke FormatReal, [xdi + 4*xcx].MEMLANE.r4Bytes, addr cSize, FALSE
  .if dRow == 0
    invoke wsprintf, addr cDetail, $OfsCStr("%s now, %u blocks"), addr cSize, [xdi].MEMLANE.dBlocks
  .else
    invoke FormatTime, dAge, addr cTime
    invoke wsprintf, addr cDetail, $OfsCStr("%s, %s ago"), addr cSize, addr cTime
  .endif
  invoke FormatReal, r4Diff, addr cSize, TRUE
  invoke wsprintf, addr cMore, $OfsCStr("%s compared with the mark"), addr cSize
  Scaled 29
  mov dBig, eax                                         ;Height of the lines
  Scaled 21
  mov dSmall, eax
  Scaled 14
  mov dGap, eax
  invoke SelectObject, xbx, [xsi].hBigFont
  mov dWidth, $32($invoke(TextWidth, xbx, addr cTitle))
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke TextWidth, xbx, addr cDetail
  .if eax > dWidth
    mov dWidth, eax
  .endif
  invoke TextWidth, xbx, addr cMore
  .if eax < dWidth
    mov eax, dWidth
  .endif
  add eax, dGap
  add eax, dGap
  add eax, $Px(5)                                            ;Colored line at the left side
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, $Px(2*MARGIN)
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  mov dWidth, eax
  mov eax, dBig
  add eax, dSmall
  .if cMore[0] != 0
    add eax, dSmall
  .endif
  add eax, dGap
  mov dHigh, eax

  ;Beside the pointer
  mov eax, [xsi].sdMouseX
  mov ecx, [xsi].sdMouseY
  add eax, $Px(18)                                           ;Right of the pointer, below its arrow
  add ecx, $Px(20)
  mov edx, [xsi].Camera.dSizeX
  sub edx, dWidth
  sub edx, $Px(6)                                            ;Distance to the edge of the picture
  .if SDWORD ptr eax > edx
    mov eax, edx
  .endif
  mov sdX, eax
  mov edx, [xsi].Camera.dSizeY
  sub edx, dHigh
  sub edx, $Px(6)
  .if SDWORD ptr ecx > edx
    sub ecx, dHigh
    sub ecx, $Px(34)                                         ;Above the pointer
  .endif
  mov sdY, ecx
  invoke GdiFlush
  OCall xsi.DrawPanel, sdX, sdY, dWidth, dHigh, [xsi].Colors.dEdge
  mov eax, [xdi].MEMLANE.dKind
  imul eax, eax, sizeof LANDCOLOR
  lea xcx, KindColors
  .if [xsi].bContrast != FALSE
    lea xcx, KindContrast
  .endif
  add xcx, xax
  mov dColor, $32($invoke(PackColor, xcx))
  mov eax, dHigh
  sub eax, 2
  mov dInner, eax
  mov eax, sdX
  inc eax
  mov Rct.left, eax
  mov eax, sdY
  inc eax
  mov Rct.top, eax
  Box Rct.left, Rct.top, $Px(4), dInner, dColor              ;The color of the ridge
  mov eax, sdX
  add eax, dWidth
  sub eax, dGap
  mov Rct.right, eax
  mov eax, dGap
  add eax, $Px(4)
  add Rct.left, eax
  mov eax, dGap
  shr eax, 1
  dec eax
  add Rct.top, eax
  mov eax, Rct.top
  add eax, dBig
  mov Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hBigFont
  invoke WriteLine, xbx, addr cTitle, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dBright
  invoke SelectObject, xbx, [xsi].hTextFont
  m2m Rct.top, Rct.bottom, eax
  add eax, dSmall
  mov Rct.bottom, eax
  invoke WriteLine, xbx, addr cDetail, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dGold
  m2m Rct.top, Rct.bottom, eax
  add eax, dSmall
  mov Rct.bottom, eax
  invoke WriteLine, xbx, addr cMore, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dSoft
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawLegend
; Purpose:    Show the meaning of the colors.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawLegend, uses xbx xdi xsi
  local Rct:RECT, dHigh:DWORD, dSquare:DWORD, dColor:DWORD, pName:POINTER, sdY:SDWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke GdiFlush
  Scaled LOWER_BAR
  mov dHigh, eax
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov Rct.top, ecx
  Box 0, Rct.top, [xsi].Camera.dSizeX, dHigh, [xsi].Colors.dPanel
  Box 0, Rct.top, [xsi].Camera.dSizeX, 1, [xsi].Colors.dEdge
  Scaled 12
  mov dSquare, eax
  mov eax, dHigh
  sub eax, dSquare
  shr eax, 1
  inc eax
  add eax, Rct.top
  mov sdY, eax
  m2m Rct.bottom, [xsi].Camera.dSizeY, eax
  m2m Rct.left, $Px(MARGIN), eax
  invoke SelectObject, xbx, [xsi].hTextFont
  xor edi, edi
  .while edi <= KIND_COUNT
    imul eax, edi, sizeof LANDCOLOR
    lea xcx, KindColors
    .if [xsi].bContrast != FALSE
      lea xcx, KindContrast
    .endif
    add xcx, xax
    .if edi == KIND_COUNT
      lea xcx, RiseColor
      .if [xsi].bContrast != FALSE
        lea xcx, RiseContrast
      .endif
    .endif
    mov dColor, $32($invoke(PackColor, xcx))
    OCall xsi.DrawSquare, Rct.left, sdY, dSquare, dColor
    mov eax, dSquare
    add eax, $Px(7)                                     ;Gap between the square and its text
    add Rct.left, eax
    m2m Rct.right, [xsi].Camera.dSizeX, eax
    lea xcx, KindNames
    m2m pName, [xcx + sizeof(POINTER)*xdi], xax
    invoke WriteLine, xbx, pName, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dSoft
    invoke TextWidth, xbx, pName
    add Rct.left, eax
    Scaled 20
    add Rct.left, eax
    invoke GdiFlush
    inc edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawList
; Purpose:    Show the blocks of the chosen lane: those that have grown most since the mark first.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawList, uses xbx xdi xsi
  local Rct:RECT, dWidth:DWORD, dHigh:DWORD, sdLeft:SDWORD, sdRight:SDWORD, sdBottom:SDWORD, dLine:DWORD, dIndex:DWORD, dColor:DWORD
  local cText[MAX_PATH + 40]:CHR, cSize[40]:CHR, cGrow[40]:CHR, pLane:POINTER, r4Diff:REAL4, dSize:DWORD, dChange:DWORD, dPart:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  Scaled LIST_WIDTH
  mov dWidth, eax
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, eax
  mov sdLeft, ecx
  Scaled UPPER_BAR
  mov Rct.top, eax
  Scaled LOWER_BAR
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov sdBottom, ecx
  sub ecx, Rct.top
  mov dHigh, ecx
  invoke GdiFlush
  OCall xsi.Shade, sdLeft, Rct.top, dWidth, dHigh, [xsi].Colors.dPanel
  Box sdLeft, Rct.top, 1, dHigh, [xsi].Colors.dEdge
  mov eax, sdLeft
  add eax, $Px(14)
  mov sdLeft, eax
  mov eax, [xsi].Camera.dSizeX
  sub eax, $Px(14)
  mov sdRight, eax

  ;Lane
  mov eax, [xsi].Land.dChosen
  .if eax >= LANE_COUNT
    ExitMethod
  .endif
  imul eax, eax, sizeof MEMLANE
  lea xcx, [xsi].Scan.Lanes
  add xcx, xax
  mov pLane, xcx
  movss xmm0, [xcx].MEMLANE.r4Bytes
  subss xmm0, [xcx].MEMLANE.r4Mark
  movss r4Diff, xmm0
  m2m Rct.left, sdLeft, eax
  m2m Rct.right, sdRight, eax
  Scaled 72
  mov Rct.top, eax
  Scaled 100
  mov Rct.bottom, eax
  OCall [xsi].Scan::MemScan.LaneName, [xsi].Land.dChosen, addr cText
  invoke SelectObject, xbx, [xsi].hBigFont
  invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dGold
  invoke SelectObject, xbx, [xsi].hTextFont
  m2m Rct.top, Rct.bottom, eax
  Scaled 122
  mov Rct.bottom, eax
  mov xcx, pLane
  invoke FormatReal, [xcx].MEMLANE.r4Bytes, addr cSize, FALSE
  invoke FormatReal, r4Diff, addr cGrow, TRUE
  mov xcx, pLane
  invoke wsprintf, addr cText, $OfsCStr("%s in %u blocks, %s since the mark"), addr cSize, [xcx].MEMLANE.dBlocks, addr cGrow
  invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dBright
  m2m Rct.top, Rct.bottom, eax
  Scaled 144
  mov Rct.bottom, eax
  invoke wsprintf, addr cText, $OfsCStr("%u new ones, %u have gone"), [xsi].Scan.dNew, [xsi].Scan.dGone
  invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dSoft
  Scaled 154
  mov Rct.top, eax
  mov eax, sdRight
  sub eax, sdLeft
  mov dPart, eax
  invoke GdiFlush
  Box sdLeft, Rct.top, dPart, 1, [xsi].Colors.dEdge

  ;Blocks
  Scaled LIST_LINE
  mov dLine, eax
  Scaled 82
  mov dSize, eax                                        ;Width of the columns
  mov dChange, eax
  Scaled LIST_TOP
  mov Rct.top, eax
  lea xdi, [xsi].Scan.Top_
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].Scan.dTop
    mov eax, Rct.top
    add eax, dLine
    .break .if SDWORD ptr eax > sdBottom
    mov Rct.bottom, eax
    ;Change, size, name from right to left
    m2m Rct.right, sdRight, eax
    m2m Rct.left, sdLeft, eax
    mov eax, [xdi].MEMTOP.r4Change
    and eax, 7FFFFFFFh
    .if eax != 0
      m2m dColor, [xsi].Colors.dAlert, eax
      .if [xdi].MEMTOP.r4Change & 80000000h
        m2m dColor, [xsi].Colors.dSoft, eax
      .endif
      invoke FormatReal, [xdi].MEMTOP.r4Change, addr cGrow, TRUE
      .if [xdi].MEMTOP.bNew != FALSE
        invoke StrCopy, addr cGrow, $OfsCStr("new")
      .endif
      invoke WriteLine, xbx, addr cGrow, addr Rct, DT_RIGHT or DT_VCENTER, dColor
    .endif
    mov eax, dChange
    sub Rct.right, eax
    invoke FormatReal, [xdi].MEMTOP.r4Commit, addr cSize, FALSE
    invoke WriteLine, xbx, addr cSize, addr Rct, DT_RIGHT or DT_VCENTER, [xsi].Colors.dNormal
    mov eax, dSize
    sub Rct.right, eax
    OCall [xsi].Scan::MemScan.BlockName, [xsi].Land.dChosen, addr [xdi].MEMTOP.qBase, addr cText
    invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dBright
    m2m Rct.top, Rct.bottom, eax
    add xdi, sizeof MEMTOP
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawNote
; Purpose:    Write a line of text on a small panel of its own.
; Arguments:  Arg1: -> Text.
;             Arg2: TRUE: in the middle, FALSE: at the left side.
;             Arg3: Upper edge.
;             Arg4: Font.
;             Arg5: Color of the text.
; Return:     Nothing.

Method Application.DrawNote, uses xbx xsi, pText:POINTER, bMiddle:DWORD, sdTop:SDWORD, hFont:HFONT, dColor:DWORD
  local Rct:RECT, dWidth:DWORD, dHigh:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke SelectObject, xbx, hFont
  invoke TextWidth, xbx, pText
  add eax, $Px(24)                                           ;12 on each side of the text
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, $Px(2*MARGIN)
  .if [xsi].bShowList != FALSE && bMiddle == FALSE
    mov dWidth, eax
    Scaled LIST_WIDTH
    sub ecx, eax
    mov eax, dWidth
  .endif
  .if SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  mov dWidth, eax
  m2m Rct.left, $Px(MARGIN), ecx
  .if bMiddle != FALSE
    mov ecx, [xsi].Camera.dSizeX
    sub ecx, eax
    sar ecx, 1
    mov Rct.left, ecx
  .endif
  Scaled 28
  mov xcx, hFont
  .if xcx == [xsi].hBigFont
    Scaled 40
  .endif
  mov dHigh, eax
  m2m Rct.top, sdTop, ecx
  add eax, sdTop
  mov Rct.bottom, eax
  invoke GdiFlush
  OCall xsi.DrawPanel, Rct.left, Rct.top, dWidth, dHigh, [xsi].Colors.dEdge
  mov eax, Rct.left
  add eax, dWidth
  sub eax, $Px(12)
  mov Rct.right, eax
  mov eax, $Px(12)
  add Rct.left, eax
  invoke WriteLine, xbx, pText, addr Rct, DT_LEFT or DT_VCENTER or DT_PATH_ELLIPSIS, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPanel
; Purpose:    Draw the background of a text: dark, almost not transparent, with a thin border and round
;             corners. The GDI output must be flushed before.
; Arguments:  Arg1-4: Left, top, width and height.
;             Arg5: Color of the border, 00RRGGBBh.
; Return:     Nothing.

Method Application.DrawPanel, uses xsi, sdX:SDWORD, sdY:SDWORD, sdCX:SDWORD, sdCY:SDWORD, dEdge:DWORD
  local sdLeft:SDWORD, sdTop:SDWORD, sdRight:SDWORD, sdBottom:SDWORD, sdWide:SDWORD, sdHigh:SDWORD

  SetObject xsi
  mov eax, sdX
  inc eax
  mov sdLeft, eax                                       ;Inside the border
  add eax, sdCX
  sub eax, 3
  mov sdRight, eax
  mov eax, sdY
  inc eax
  mov sdTop, eax
  add eax, sdCY
  sub eax, 3
  mov sdBottom, eax
  mov eax, sdCX
  sub eax, 2
  mov sdWide, eax
  mov eax, sdCY
  sub eax, 2
  mov sdHigh, eax
  OCall xsi.Shade, sdLeft, sdTop, sdWide, sdHigh, [xsi].Colors.dPanel
  for PosY, <sdTop, sdBottom>                           ;Corners
    Box sdLeft, PosY, 1, 1, dEdge
    Box sdRight, PosY, 1, 1, dEdge
  endm
  inc sdLeft
  inc sdTop
  inc sdRight
  inc sdBottom
  sub sdWide, 2
  sub sdHigh, 2
  Box sdLeft, sdY, sdWide, 1, dEdge
  Box sdLeft, sdBottom, sdWide, 1, dEdge
  Box sdX, sdTop, 1, sdHigh, dEdge
  Box sdRight, sdTop, 1, sdHigh, dEdge
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPart
; Purpose:    Draw a button of the upper bar and remember its place for the mouse.
; Arguments:  Arg1: -> Text.
;             Arg2: -> RECT.
;             Arg3: Action, see SCREENPART.
;             Arg4: TRUE: switched on.
;             Arg5: Color of the text.
; Return:     Nothing.

Method Application.DrawPart, uses xbx xdi xsi, pText:POINTER, pRect:POINTER, dAction:DWORD, bOn:DWORD, dColor:DWORD
  local dWidth:DWORD, dHigh:DWORD, dBack:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dBack, -1                                         ;None
  .if bOn != FALSE
    m2m dBack, [xsi].Colors.dLine, eax
    m2m dColor, [xsi].Colors.dLineText, eax
  .endif
  mov eax, dAction
  .if eax == [xsi].dPartHover
    .if dBack == -1
      m2m dBack, [xsi].Colors.dHover, eax
      m2m dColor, [xsi].Colors.dHoverText, eax
    .elseif [xsi].bContrast == FALSE
      m2m dColor, [xsi].Colors.dBright, eax
    .endif
  .endif
  .if dBack != -1
    invoke GdiFlush
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    mov dWidth, eax
    mov eax, [xbx].RECT.bottom
    sub eax, [xbx].RECT.top
    mov dHigh, eax
    Box [xbx].RECT.left, [xbx].RECT.top, dWidth, dHigh, dBack
  .endif
  invoke WriteLine, [xsi].Camera.hDC, pText, xbx, DT_CENTER or DT_VCENTER or DT_PATH_ELLIPSIS, dColor
  mov eax, [xsi].dParts
  .if eax < PART_COUNT
    imul eax, eax, sizeof SCREENPART
    lea xdi, [xsi].Parts
    add xdi, xax
    s2s [xdi].SCREENPART.Place, RECT ptr [xbx], xmm0, xmm1, xax, xcx
    m2m [xdi].SCREENPART.dAction, dAction, eax
    inc [xsi].dParts
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPicture
; Purpose:    Draw the city and everything in front of it into the memory bitmap.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPicture, uses xbx xdi xsi
  local qBegin:QWORD, qEnd:QWORD

  SetObject xsi
  .if [xsi].Camera.pPixels == NULL
    ExitMethod
  .endif
  invoke QueryPerformanceCounter, addr qBegin
  OCall xsi.PlaceCamera
  OCall [xsi].Camera::D3RasterCamera.BeginScene
  OCall [xsi].Land::MemLand.Draw, addr [xsi].Camera
  OCall [xsi].Camera::D3RasterCamera.EndScene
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
  inc [xsi].dPictures
  mov [xsi].bDirty, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawSigns
; Purpose:    Write the names of the lanes at the front edge, or at the back edge if this is nearer.
; Arguments:  None.
; Return:     Nothing.
; Note:       Lanes that grow all the time come first and get a red sign with the growth per minute. The
;             signs may stand in several lines below each other, a post leads to the ridge.

SIGN_LINES          equ   9

Method Application.DrawSigns, uses xbx xdi xsi
  local dPass:DWORD, dLane:DWORD, cText[100]:CHR, cRate[40]:CHR, ptFront:POINT, ptBack:POINT, bBack:DWORD, Rct:RECT, RctCut:RECT
  local dUsed:DWORD, dCount:DWORD, dLine:DWORD, dHigh:DWORD, dWidth:DWORD, r4Z:REAL4, dBack:DWORD, dSignEdge:DWORD, dColor:DWORD, dChars:DWORD
  local sdLower:SDWORD, szExtent:POINT, dPost:DWORD, sdRight:SDWORD, dStage:DWORD

  SetObject xsi
  mov [xsi].dSigns, 0
  invoke SelectObject, [xsi].Camera.hDC, [xsi].hTextFont
  Scaled LOWER_BAR
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov sdLower, ecx
  m2m sdRight, [xsi].Camera.dSizeX, eax
  .if [xsi].bShowList != FALSE
    Scaled LIST_WIDTH
    sub sdRight, eax
  .endif
  mov eax, [xsi].Scan.dRows
  .if eax == 0
    ExitMethod
  .endif
  dec eax
  m2m r4Z, [xsi + 4*xax].$Obj(Application).Land.r4RowZ, ecx
  mov dStage, 0                                         ;0 = posts, 1 = signs. So no post covers a sign
@@Stage:
  mov dUsed, 0
  mov dPass, 0
  .while dPass < 2
    mov dLane, 0
    lea xbx, [xsi].Scan.Lanes
    .while dLane < LANE_COUNT
      mov eax, TRUE
      sub eax, dPass
      .if [xbx].MEMLANE.bUsed == FALSE || eax != [xbx].MEMLANE.bSteady
        jmp @@Next
      .endif
      OCall [xsi].Scan::MemScan.LaneName, dLane, addr cText
      .if [xbx].MEMLANE.bSteady != FALSE
        invoke FormatReal, [xbx].MEMLANE.r4Rate, addr cRate, TRUE
        invoke StrCat, addr cText, $OfsCStr("  ")
        invoke StrCat, addr cText, addr cRate
        invoke StrCat, addr cText, $OfsCStr("/min")
      .endif
      ;The nearer edge is the lower one in the picture
      OCall xsi.Project, [xbx].MEMLANE.r4X, $CReal4(0.0), $CReal4(0.0), addr ptFront
      mov edi, eax
      OCall xsi.Project, [xbx].MEMLANE.r4X, $CReal4(0.0), r4Z, addr ptBack
      mov bBack, eax
      .if edi == FALSE && eax == FALSE
        jmp @@Next
      .endif
      mov eax, ptBack.y
      .if edi == FALSE || (bBack != FALSE && SDWORD ptr eax > ptFront.y)
        m2m ptFront.x, ptBack.x, eax
        m2m ptFront.y, ptBack.y, eax
      .endif
      mov eax, ptFront.x
      mov ecx, ptFront.y
      .if SDWORD ptr eax < 0 || SDWORD ptr eax >= sdRight || SDWORD ptr ecx < 0 || SDWORD ptr ecx >= sdLower
        jmp @@Next
      .endif
      mov dChars, $32($invoke(lstrlen, addr cText))
      invoke GetTextExtentPoint32, [xsi].Camera.hDC, addr cText, dChars, addr szExtent
      mov eax, szExtent.x
      add eax, $Px(12)                                  ;6 on each side
      mov dWidth, eax
      shr eax, 1
      mov ecx, ptFront.x
      sub ecx, eax
      mov eax, sdRight                                  ;The whole sign stays in the picture
      sub eax, dWidth
      sub eax, $Px(4)
      .if SDWORD ptr ecx > eax
        mov ecx, eax
      .endif
      .if SDWORD ptr ecx < $Px(4)
        mov ecx, $Px(4)
      .endif
      mov Rct.left, ecx
      add ecx, dWidth
      mov Rct.right, ecx
      mov eax, szExtent.y
      add eax, $Px(4)
      mov dHigh, eax
      mov eax, ptFront.y
      add eax, $Px(10)                                  ;Length of the post
      mov Rct.top, eax
      add eax, dHigh
      mov Rct.bottom, eax

      ;Free place?
      mov dLine, 0
      .while TRUE
        mov eax, Rct.bottom
        .if SDWORD ptr eax > sdLower
          mov dLine, SIGN_LINES
        .endif
        .break .if dLine == SIGN_LINES
        mov dCount, 0
        lea xdi, [xsi].SignRects
        .while TRUE
          mov eax, dCount
          .break .if eax >= dUsed
          invoke IntersectRect, addr RctCut, addr Rct, xdi
          .break .if eax != 0
          add xdi, sizeof RECT
          inc dCount
        .endw
        mov eax, dCount
        .break .if eax == dUsed
        mov eax, dHigh                                  ;One line lower
        add eax, $Px(4)
        add Rct.top, eax
        add Rct.bottom, eax
        inc dLine
      .endw
      .if dLine == SIGN_LINES
        jmp @@Next
      .endif
      s2s RECT ptr [xdi], Rct, xmm0, xmm1, xax, xcx
      invoke InflateRect, xdi, 2, 2
      mov eax, dUsed
      m2m [xsi + sizeof(DWORD)*xax].$Obj(Application).SignLanes, dLane, ecx
      inc dUsed
      m2m [xsi].dSigns, dUsed, eax

      m2m dBack, [xsi].Colors.dSignBack, eax
      m2m dSignEdge, [xsi].Colors.dSignEdge_, eax
      m2m dColor, [xsi].Colors.dBright, eax
      .if [xbx].MEMLANE.bSteady != FALSE
        mov dBack, 00B02818h                            ;Red, white text
        mov dSignEdge, 00FF9080h
        mov dColor, 00FFFFFFh
      .endif
      mov eax, dLane
      .if eax == [xsi].Land.dHover || (eax == [xsi].Land.dChosen && [xsi].bShowList != FALSE)
        m2m dSignEdge, [xsi].Colors.dSignMark, eax
      .endif
      mov eax, Rct.top
      sub eax, ptFront.y
      mov dPost, eax
      invoke GdiFlush
      .if dStage == 0
        Box ptFront.x, ptFront.y, 1, dPost, dSignEdge
        jmp @@Next
      .endif
      Box Rct.left, Rct.top, dWidth, dHigh, dSignEdge
      add Rct.left, 1
      add Rct.top, 1
      sub dWidth, 2
      sub dHigh, 2
      Box Rct.left, Rct.top, dWidth, dHigh, dBack
      sub Rct.left, 1
      sub Rct.top, 1
      invoke WriteLine, [xsi].Camera.hDC, addr cText, addr Rct, DT_CENTER or DT_VCENTER, dColor
    @@Next:
      add xbx, sizeof MEMLANE
      inc dLane
    .endw
    inc dPass
  .endw
  inc dStage
  cmp dStage, 2
  jne @@Stage
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawSquare
; Purpose:    Draw a small square with the color of a file. High contrast: with a border.
; Arguments:  Arg1-2: Position.
;             Arg3: Size.
;             Arg4: Color, 00RRGGBBh.
; Return:     Nothing.

Method Application.DrawSquare, uses xsi, sdX:SDWORD, sdY:SDWORD, dSide:DWORD, dColor:DWORD
  SetObject xsi
  .if [xsi].bContrast != FALSE
    Box sdX, sdY, dSide, dSide, 00FFFFFFh               ;White inside black: seen on every background
    inc sdX
    inc sdY
    sub dSide, 2
    Box sdX, sdY, dSide, dSide, 00000000h
    inc sdX
    inc sdY
    sub dSide, 2
  .endif
  Box sdX, sdY, dSide, dSide, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawStart
; Purpose:    Show the list of the running programs.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawStart, uses xbx xdi xsi
  local Rct:RECT, cText[128]:CHR, cSize[40]:CHR, sdLeft:SDWORD, dWidth:DWORD, dHigh:DWORD, dLine:DWORD, dLines:DWORD, dIndex:DWORD
  local dColor:DWORD, dSoftText:DWORD, sdEdge:SDWORD, sdTop:SDWORD, dInner:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  FullRect 34
  invoke SelectObject, xbx, [xsi].hHugeFont
  invoke WriteShadowText, xbx, $OfsCStr("MemView3D"), addr Rct, DT_CENTER or DT_TOP, [xsi].Colors.dTitle
  .if [xsi].r4Message == 0                              ;A message is shown at the same place
    FullRect 114
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, $OfsCStr("The memory of which program should be shown?"), addr Rct, DT_CENTER or DT_TOP, [xsi].Colors.dPlain
  .endif

  Scaled 640
  mov dWidth, eax
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, eax
  sar ecx, 1
  mov sdLeft, ecx
  ;Filter
  Scaled 154
  mov sdTop, eax
  Scaled 36
  mov dHigh, eax
  invoke GdiFlush
  OCall xsi.DrawPanel, sdLeft, sdTop, dWidth, dHigh, [xsi].Colors.dFocus
  mov eax, sdLeft
  add eax, $Px(14)
  mov Rct.left, eax
  mov eax, sdLeft
  add eax, dWidth
  sub eax, $Px(14)
  mov Rct.right, eax
  mov eax, sdTop
  mov Rct.top, eax
  add eax, dHigh
  mov Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  .if [xsi].cFind[0] == 0
    invoke WriteLine, xbx, $OfsCStr("Type a part of the name"), addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dSoft
  .else
    invoke wsprintf, addr cText, $OfsCStr("%s_"), addr [xsi].cFind
    invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dBright
  .endif
  invoke wsprintf, addr cText, $OfsCStr("%u of %u programs"), [xsi].Programs.dShown, [xsi].Programs.dPrograms
  invoke WriteLine, xbx, addr cText, addr Rct, DT_RIGHT or DT_VCENTER, [xsi].Colors.dSoft

  ;Lines
  OCall xsi.StartLines
  mov dLines, eax
  Scaled START_LINE
  mov dLine, eax
  imul eax, dLines
  add eax, $Px(8)
  mov dHigh, eax
  Scaled START_TOP
  mov Rct.top, eax
  sub eax, $Px(4)
  mov sdTop, eax
  invoke GdiFlush
  OCall xsi.DrawPanel, sdLeft, sdTop, dWidth, dHigh, [xsi].Colors.dEdge
  mov eax, [xsi].sdRowTop
  mov dIndex, eax
  .while dLines != 0
    mov eax, dIndex
    .break .if eax >= [xsi].Programs.dShown
    OCall [xsi].Programs::MemList.GetShown, dIndex
    mov xdi, xax
    m2m dColor, [xsi].Colors.dNormal, eax
    m2m dSoftText, [xsi].Colors.dSoft, eax
    mov eax, dIndex
    .if eax == [xsi].sdRow
      m2m dColor, [xsi].Colors.dHoverText, eax
      .if [xsi].bContrast != FALSE
        mov dSoftText, eax
      .endif
      mov eax, sdLeft
      add eax, $Px(4)
      mov sdEdge, eax
      mov eax, dWidth
      sub eax, $Px(8)
      mov dInner, eax
      invoke GdiFlush
      Box sdEdge, Rct.top, dInner, dLine, [xsi].Colors.dHover
    .endif
    mov eax, Rct.top
    add eax, dLine
    mov Rct.bottom, eax
    mov eax, sdLeft
    add eax, $Px(14)
    mov Rct.left, eax
    mov eax, sdLeft
    add eax, dWidth
    sub eax, $Px(14)
    mov Rct.right, eax
    .if [xdi].MEMPROGRAM.r4Private & 80000000h          ;-1
      m2m dColor, dSoftText, eax
      invoke WriteLine, xbx, $OfsCStr("protected by Windows"), addr Rct, DT_RIGHT or DT_VCENTER, dSoftText
    .else
      invoke FormatReal, [xdi].MEMPROGRAM.r4Private, addr cSize, FALSE
      invoke WriteLine, xbx, addr cSize, addr Rct, DT_RIGHT or DT_VCENTER, dColor
    .endif
    Scaled 250
    sub Rct.right, eax
    invoke wsprintf, addr cText, $OfsCStr("PID %u"), [xdi].MEMPROGRAM.dPid
    .if [xdi].MEMPROGRAM.bWow64 != FALSE
      invoke StrCat, addr cText, $OfsCStr(", 32 bit")
    .endif
    mov eax, Rct.right
    mov sdEdge, eax
    Scaled 10
    sub Rct.right, eax
    invoke WriteLine, xbx, addr [xdi].MEMPROGRAM.cName, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, dColor
    m2m Rct.left, sdEdge, eax
    mov eax, sdLeft
    add eax, dWidth
    mov Rct.right, eax
    invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, dSoftText
    m2m Rct.top, Rct.bottom, eax
    inc dIndex
    dec dLines
  .endw
  FullRect 0
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke WriteShadowText, xbx, $OfsCStr("The program is only read. Its memory is never changed."), addr Rct, DT_CENTER or DT_BOTTOM, [xsi].Colors.dPlain
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawTimes
; Purpose:    Write the times beside the lines on the ground.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawTimes, uses xbx xdi xsi
  local dStep:DWORD, r4Age:REAL4, r4X:REAL4, r4Z:REAL4, Point_:POINT, Rct:RECT, cText[64]:CHR, cTime[40]:CHR, dHigh:DWORD, sdMark:SDWORD, dColor:DWORD

  SetObject xsi
  invoke SelectObject, [xsi].Camera.hDC, [xsi].hTextFont
  Scaled 18
  mov dHigh, eax
  ;Beside the ground, at the side that no ridge hides. The text is always outside
  m2m r4X, $CReal4(-36.0), eax
  mov edi, DT_RIGHT or DT_VCENTER or DT_NOCLIP
  xorps xmm1, xmm1
  comiss xmm1, [xsi].Camera.VectronZ.Vt.r4X
  .if !CARRY?
    m2m r4X, $CReal4(1236.0), eax
    mov edi, DT_LEFT or DT_VCENTER or DT_NOCLIP
  .endif
  comiss xmm1, [xsi].Camera.VectronX.Vt.r4X
  .if !CARRY?                                           ;From the back side
    xor edi, DT_LEFT or DT_RIGHT
  .endif
  OCall [xsi].Land::MemLand.TimeStep
  mov dStep, eax
  xor ebx, ebx
  mov sdMark, -1000                                     ;Far outside of the picture
  .while TRUE
    .if ebx == 0
      mov ecx, [xsi].Scan.dTicks[0]                     ;The mark first
      sub ecx, [xsi].Scan.dMarkTick
      invoke FormatTime, ecx, addr cTime
      invoke wsprintf, addr cText, $OfsCStr("Mark, %s"), addr cTime
      m2m r4Z, [xsi].Land.r4MarkZ, eax
      m2m dColor, [xsi].Colors.dGold, eax
    .else
      lea eax, [xbx - 1]
      cvtsi2ss xmm0, eax
      movss r4Age, xmm0
      comiss xmm0, [xsi].Land.r4GoalSpan
      .break .if !CARRY?
      .if eax == 0
        invoke StrCopy, addr cText, offset szNow
      .else
        mov ecx, eax
        invoke FormatTime, ecx, addr cText
      .endif
      OCall [xsi].Land::MemLand.AgeToZ, r4Age
      movss r4Z, xmm0
      m2m dColor, [xsi].Colors.dPlain, eax
    .endif
    OCall xsi.Project, r4X, $CReal4(0.0), r4Z, addr Point_
    .if eax != FALSE
      mov eax, Point_.y
      sub eax, sdMark
      .if SDWORD ptr eax < 0
        neg eax
      .endif
      .if eax >= dHigh                                  ;Not on the text of the mark
        .if ebx == 0
          m2m sdMark, Point_.y, eax
        .endif
        m2m Rct.left, Point_.x, eax
        mov Rct.right, eax
        mov eax, dHigh
        shr eax, 1
        mov ecx, Point_.y
        sub ecx, eax
        mov Rct.top, ecx
        add ecx, dHigh
        mov Rct.bottom, ecx
        invoke WriteShadowText, [xsi].Camera.hDC, addr cText, addr Rct, edi, dColor
      .endif
    .endif
    .if ebx == 0
      mov ebx, 1                                        ;1 more than the time
    .else
      add ebx, dStep
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawUpperBar
; Purpose:    Draw the bar with the name of the program and the buttons.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawUpperBar, uses xbx xdi xsi
  local cText[256]:CHR, cSize[40]:CHR, cGrow[40]:CHR, cTime[40]:CHR, Rct:RECT, dHigh:DWORD, dWidth:DWORD, dIndex:DWORD, dAction:DWORD
  local bOn:DWORD, pText:POINTER, sdRight:SDWORD, r4Diff:REAL4

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  mov [xsi].dParts, 0
  Scaled UPPER_BAR
  mov dHigh, eax
  invoke GdiFlush
  Box 0, 0, [xsi].Camera.dSizeX, dHigh, [xsi].Colors.dPanel
  dec dHigh
  Box 0, dHigh, [xsi].Camera.dSizeX, 1, [xsi].Colors.dEdge

  ;Buttons, from right to left
  invoke SelectObject, xbx, [xsi].hTextFont
  mov eax, [xsi].Camera.dSizeX
  sub eax, $Px(MARGIN)
  mov Rct.right, eax
  Scaled 16
  mov Rct.top, eax
  Scaled 46
  mov Rct.bottom, eax
  mov dIndex, BUTTON_COUNT
  .while dIndex != 0
    dec dIndex
    imul eax, dIndex, sizeof SCREENBUTTON
    lea xcx, Buttons
    add xcx, xax
    m2m pText, [xcx].SCREENBUTTON.pText, xax
    mov eax, DWORD ptr [xcx].SCREENBUTTON.xCommand
    mov dAction, eax
    mov bOn, FALSE
    .if eax == IDM_LIST
      m2m bOn, [xsi].bShowList, ecx
    .elseif eax == IDM_KEYS
      m2m bOn, [xsi].bShowHelp, ecx
    .elseif eax == IDM_GROW && [xsi].Land.r4GoalMode != 0
      mov bOn, TRUE
      mov dAction, IDM_SIZE                             ;The next click goes back
    .endif
    mov dWidth, $32($invoke(TextWidth, xbx, pText))
    Scaled 20                                           ;10 on each side of the text
    add dWidth, eax
    mov eax, Rct.right
    sub eax, dWidth
    mov ecx, [xsi].Camera.dSizeX
    shr ecx, 2
    .break .if SDWORD ptr eax < ecx                     ;Narrow window: the name needs a place
    mov Rct.left, eax
    OCall xsi.DrawPart, pText, addr Rct, dAction, bOn, [xsi].Colors.dNormal
    mov eax, Rct.left
    sub eax, $Px(4)                                     ;Gap between the buttons
    mov Rct.right, eax
  .endw
  mov eax, Rct.right
  sub eax, $Px(MARGIN)
  mov sdRight, eax

  m2m Rct.left, $Px(MARGIN), eax
  m2m Rct.right, sdRight, eax
  Scaled 4
  mov Rct.top, eax
  Scaled 34
  mov Rct.bottom, eax
  invoke wsprintf, addr cText, $OfsCStr("%s"), addr [xsi].cProgram
  .if [xsi].Scan.bEnded != FALSE
    invoke StrCat, addr cText, $OfsCStr("  has ended")
  .endif
  invoke SelectObject, xbx, [xsi].hBigFont
  invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dGold

  movss xmm0, [xsi].Scan.r4Private
  subss xmm0, [xsi].Scan.r4PrivateMark
  movss r4Diff, xmm0
  invoke FormatReal, [xsi].Scan.r4Private, addr cSize, FALSE
  invoke FormatReal, r4Diff, addr cGrow, TRUE
  mov ecx, [xsi].Scan.dTicks[0]
  sub ecx, [xsi].Scan.dMarkTick
  invoke FormatTime, ecx, addr cTime
  invoke wsprintf, addr cText, $OfsCStr("PID %u, private memory %s, %s in %s"), [xsi].Scan.dPid, addr cSize, addr cGrow, addr cTime
  Scaled 35
  mov Rct.top, eax
  Scaled 58
  mov Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dSoft
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the application.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD
  local Rct:RECT, hBmp:HBITMAP, dArgs:DWORD, pArgs:POINTER

  SetObject xsi
  ACall xsi.Init
  OCall [xsi].Scene::D3Scene.Init, xsi
  OCall [xsi].Camera::D3RasterCamera.Init, xsi
  m2z [xsi].Camera.r4HeadB                              ;No light at the camera
  m2z [xsi].Camera.r4HeadG
  m2z [xsi].Camera.r4HeadR
  m2z [xsi].Camera.r4Layer2
  mov [xsi].Camera.dHazeColor, 005C70A4h                ;Horizon, see MemLand.DrawSky
  m2m [xsi].Camera.r4ViewTan, r4ViewTangent, eax
  OCall [xsi].Programs::MemList.Init, xsi
  OCall [xsi].Scan::MemScan.Init, xsi
  OCall [xsi].Land::MemLand.Init, xsi, addr [xsi].Scan

  ;Textures
  xor ebx, ebx
  .while ebx < TEX_COUNT
    lea xax, TextureNames
    mov xdi, [xax + sizeof(POINTER)*xbx]
    invoke LoadPngFromResource, xdi
    .if xax != 0
      mov hBmp, xax
      invoke D3CreateTexture, hBmp
      mov [xsi + sizeof(POINTER)*xbx].$Obj(Application).Land.pTextures, xax
      invoke DeleteObject, hBmp
    .endif
    .break .if [xsi + sizeof(POINTER)*xbx].$Obj(Application).Land.pTextures == NULL
    inc ebx
  .endw
  .if ebx != TEX_COUNT || [xsi].Programs.pPrograms == NULL || [xsi].Scan.pMarkBlocks == NULL || [xsi].Land.pIndices == NULL
    invoke MessageBox, 0, $OfsCStr("There is not enough memory."), offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod                                          ;No window: Run returns immediately
  .endif
  mov [xsi].bReady, TRUE
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter

  ;Window
  OCall xsi.ReadContrast
  invoke SetRect, addr Rct, 0, 0, CLIENT_WIDTH, CLIENT_HEIGHT
  invoke AdjustWindowRectEx, addr Rct, APPSTYLE, TRUE, APPEXSTYLE
  mov eax, Rct.right
  sub eax, Rct.left                                     ;Rct.left is negative
  mov dWndWidth, eax
  mov ecx, Rct.bottom
  sub ecx, Rct.top                                      ;Rct.top is negative
  mov dWndHeight, ecx
  mov dWndPosX, $32($invoke(CenterForm, dWndWidth, $32($invoke(GetSystemMetrics, SM_CXSCREEN))))
  mov dWndPosY, $32($invoke(CenterForm, dWndHeight, $32($invoke(GetSystemMetrics, SM_CYSCREEN))))
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szMemApp, offset szAppTitle, APPSTYLE, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, pSelf
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT ;Now the DPI is known
  OCall xsi.ReadPrograms
  OCall xsi.ShowChecks
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd

  ;Program of the command line: process ID or name
  mov xbx, $invoke(GetCommandLineW)
  invoke CommandLineToArgvW, xbx, addr dArgs
  .if xax != NULL
    mov pArgs, xax
    .if dArgs > 1
      mov xbx, POINTER ptr [xax + sizeof POINTER]
      invoke StrToIntW, xbx
      mov edi, eax
      OCall [xsi].Programs::MemList.FindName, xbx
      .if xax == NULL && edi != 0
        OCall [xsi].Programs::MemList.FindPid, edi
      .endif
      .if xax != NULL
        OCall xsi.OpenProgram, [xax].MEMPROGRAM.dPid
      .else
        OCall xsi.Say, $OfsCStr("This program is not running")
      .endif
    .endif
    invoke LocalFree, pArgs
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListAt
; Purpose:    Check if a point is in the list of the blocks.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = TRUE if it is.

Method Application.ListAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].bShowList != FALSE && [xsi].dScreen == SCREEN_LAND
    Scaled LIST_WIDTH
    mov ecx, [xsi].Camera.dSizeX
    sub ecx, eax
    Scaled UPPER_BAR
    .if sdX >= ecx && sdY >= eax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MakeFonts
; Purpose:    Create the fonts and set the distances for the size of the picture and the DPI.
; Arguments:  None.
; Return:     Nothing.

MakeFont macro Font:req, Size_:req, Weight:req
  .if [xsi].Font != 0
    invoke DeleteObject, [xsi].Font
  .endif
  Scaled Size_
  neg eax
  mov sdHeight, eax
  mov [xsi].Font, $invoke(CreateFont, sdHeight, 0, 0, 0, Weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, \
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, $OfsCStr("Segoe UI"))
endm

Method Application.MakeFonts, uses xbx xdi xsi
  local sdHeight:SDWORD

  SetObject xsi
  mov edi, $32($invoke(DpiGetForWindow, [xsi].hWnd))
  xor ebx, ebx
  .while ebx < PIXEL_COUNT
    invoke DpiScale, ebx, edi
    mov [xsi + sizeof(DWORD)*xbx].$Obj(Application).dPixels, eax
    inc ebx
  .endw
  invoke DpiTextUnit, [xsi].hWnd, [xsi].Camera.dSizeX, [xsi].Camera.dSizeY, MIN_WIDTH, MIN_HEIGHT
  .if eax != [xsi].dUnit || [xsi].hTextFont == 0
    mov [xsi].dUnit, eax
    invoke SelectObject, [xsi].Camera.hDC, $invoke(GetStockObject, SYSTEM_FONT) ;None of them is in use
    MakeFont hTextFont, 15, FW_NORMAL                              ;Sizes at a picture height of 720
    MakeFont hBigFont, 21, FW_SEMIBOLD
    MakeFont hHugeFont, 60, FW_SEMIBOLD
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextPicture
; Purpose:    Read the memory and the keys, move everything and draw a picture if something has changed.
; Arguments:  None.
; Return:     eax = TRUE if a picture was drawn.

Follow macro Value:req, Goal_:req, Small:req            ;;The camera goes on as long as one value moves
  local @@Near
  Toward [xsi].Value, [xsi].Goal_, [xsi].r4Follow, [xsi].r4Time
  subss xmm0, [xsi].Goal_
  andps xmm0, OWORD ptr Mt16Abs
  comiss xmm0, Small
  jbe @@Near
  mov [xsi].bMoving, TRUE
@@Near:
endm

Method Application.NextPicture, uses xbx xsi
  local qNow:QWORD, r4Near:REAL4

  SetObject xsi
  invoke QueryPerformanceCounter, addr qNow
  fild qNow
  fild [xsi].qCounter
  fsubp st(1), st(0)
  fild [xsi].qFrequency
  fdivp st(1), st(0)
  fstp [xsi].r4Time
  m2m DWORD ptr [xsi].qCounter[0], DWORD ptr qNow[0], eax
  m2m DWORD ptr [xsi].qCounter[4], DWORD ptr qNow[4], eax

  ;Message, with the real time
  .if [xsi].r4Message != 0
    CountDown [xsi].r4Message, [xsi].r4Time
    .if [xsi].r4Message == 0
      mov [xsi].bDirty, TRUE
    .endif
  .endif
  mov eax, [xsi].r4Time                                 ;Not negative: compare like integers
  .if eax > r4MaxStep                                   ;Continue without a jump after a pause
    m2m [xsi].r4Time, r4MaxStep, eax
  .endif

  invoke GetTickCount
  mov ebx, eax
  sub eax, [xsi].dReadTick
  .if [xsi].dScreen == SCREEN_START
    .if eax >= START_READ
      OCall xsi.ReadPrograms
    .endif
  .else
    ;The scan may use 5 % of the time
    mov ecx, eax
    mov eax, [xsi].Scan.dScanUs
    xor edx, edx
    mov r4Near, ecx
    mov ecx, 50
    div ecx                                             ;[us] * 20 / 1000 = [ms]
    .if eax < MEM_WAIT
      mov eax, MEM_WAIT
    .endif
    .if r4Near >= eax && [xsi].Scan.bEnded == FALSE
      mov [xsi].dReadTick, ebx
      OCall [xsi].Scan::MemScan.Sample
      .if [xsi].Scan.bEnded == FALSE
        OCall [xsi].Land::MemLand.Update, FALSE
      .endif
      .if [xsi].bShowList != FALSE
        OCall xsi.ChooseLane
      .endif
      mov [xsi].bDirty, TRUE
    .endif

    .if [xsi].bActive != FALSE
      OCall xsi.ReadKeys
    .endif
    .if [xsi].Land.bMoving != FALSE
      OCall [xsi].Land::MemLand.Move, [xsi].r4Time
      mov [xsi].bDirty, TRUE
    .endif
    .if [xsi].bMoving != FALSE
      mov [xsi].bMoving, FALSE
      mov [xsi].bDirty, TRUE
      movss xmm0, [xsi].r4GoalDist
      mulss xmm0, $CReal4(0.0005)                       ;The movement ends when 0.05 % of the distance is left
      movss r4Near, xmm0
      Follow Focus.r4X, GoalFocus.r4X, r4Near
      Follow Focus.r4Y, GoalFocus.r4Y, r4Near
      Follow Focus.r4Z, GoalFocus.r4Z, r4Near
      Follow r4Dist, r4GoalDist, r4Near
      Follow r4Yaw, r4GoalYaw, $CReal4(0.0005)          ;[radian]
      Follow r4Pitch, r4GoalPitch, $CReal4(0.0005)
      OCall xsi.PlaceCamera
      OCall xsi.UpdateHover
    .elseif [xsi].bDirty != FALSE
      OCall xsi.UpdateHover
    .endif
  .endif

  .if [xsi].bDirty == FALSE
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.DrawPicture
  mov xbx, $invoke(GetDC, [xsi].hWnd)
  .if xbx != 0
    OCall xsi.ShowPicture, xbx
    invoke ReleaseDC, [xsi].hWnd, xbx
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnActivate
; Purpose:    Event procedure for WM_ACTIVATE message.
; Arguments:  Arg1: wParam, WA_xxx.
;             Arg2: lParam, not used.
; Return:     xax = 0.

Method Application.OnActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .if WORD ptr wParam != WA_INACTIVE
    inc eax
  .endif
  mov [xsi].bActive, eax
  .if eax == FALSE
    OCall xsi.ReleaseKeys                               ;The WM_KEYUP messages go elsewhere
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_ACTIVATE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnChar
; Purpose:    Event procedure for WM_CHAR message: the name on the start screen.
; Arguments:  Arg1: wParam, character.
;             Arg2: lParam, not used.
; Return:     xax = 0.

Method Application.OnChar, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_START
    mov eax, DWORD ptr wParam
    lea xdi, [xsi].cFind
    xor ecx, ecx
    .while CHR ptr [xdi + sizeof(CHR)*xcx] != 0
      inc ecx
    .endw
    xor edx, edx
    .if eax == VK_BACK
      .if ecx != 0
        mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], 0
        inc edx
      .endif
    .elseif eax == VK_ESCAPE
      mov CHR ptr [xdi], 0
      inc edx
    .elseif eax >= 32 && eax != 127 && ecx < LIST_FIND_CHARS
      mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
      mov CHR ptr [xdi + sizeof(CHR)*xcx + sizeof(CHR)], 0
      inc edx
    .endif
    .if edx != 0
      OCall [xsi].Programs::MemList.Filter, addr [xsi].cFind
      mov [xsi].sdRow, 0
      OCall xsi.StartStep, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: wParam, command.
;             Arg2: lParam, not used.
; Return:     xax = 0.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(DialogAbout), hIcon:HICON

  SetObject xsi
  mov [xsi].bDirty, TRUE
  movzx ebx, WORD ptr wParam
  .if ebx == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
  .elseif ebx == IDM_START
    OCall xsi.ShowStart
  .elseif ebx == IDM_FULL_SCREEN
    OCall xsi.ToggleFullScreen
  .elseif ebx == IDM_CONTRAST
    xor [xsi].bContrast, TRUE
    OCall xsi.SetColors
  .elseif ebx == IDM_INFO
    xor [xsi].bShowInfo, TRUE
  .elseif ebx == IDM_ABOUT
    OCall xsi.ReleaseKeys
    mov xbx, $New(Dlg::DialogAbout)
    mov hIcon, $invoke(LoadIcon, hInstance, $OfsCStr("ICON_APP"))
    OCall xbx::DialogAbout.Init, xsi, [xsi].hWnd, hIcon, offset szAboutText
    OCall xbx::DialogAbout.Show
    OCall xbx::DialogAbout.Done
  .elseif [xsi].dScreen == SCREEN_LAND
    .if ebx == IDM_OVERVIEW
      OCall xsi.Overview, FALSE
    .elseif ebx == IDM_MARK
      OCall [xsi].Scan::MemScan.SetMark
      OCall [xsi].Land::MemLand.Update, FALSE
      .if [xsi].bShowList != FALSE
        OCall xsi.ChooseLane
      .endif
      OCall xsi.Say, $OfsCStr("Mark set. Changes are measured from here.")
    .elseif ebx == IDM_SIZE || ebx == IDM_GROW
      sub ebx, IDM_SIZE
      cvtsi2ss xmm0, ebx                                ;0 = size, 1 = growth
      movss [xsi].Land.r4GoalMode, xmm0
      mov [xsi].Land.bMoving, TRUE
    .elseif ebx == IDM_LIST
      xor [xsi].bShowList, TRUE
      .if [xsi].bShowList != FALSE
        OCall xsi.ChooseLane
      .endif
      .if [xsi].bOverview != FALSE                      ;The free part of the picture has changed
        OCall xsi.Overview, FALSE
      .endif
    .elseif ebx == IDM_KEYS
      xor [xsi].bShowHelp, TRUE
    .endif
  .elseif ebx == IDM_KEYS
    OCall xsi.Say, $OfsCStr("Type a name, or choose a program with the mouse or the arrow keys")
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_COMMAND, wParam, lParam
    ExitMethod
  .endif
  OCall xsi.ShowChecks
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message: the window is on a monitor with another scaling
;             or the scaling was changed.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, -> RECT.
; Return:     xax = 0.

Method Application.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].bRestore == FALSE
    invoke DpiFollow, [xsi].hWnd, lParam, [xsi].bFullScreen
  .endif
  OCall xsi.MakeFonts                                   ;The picture may still have the same size
  OCall xsi.DrawPicture
  invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnGetMinMaxInfo
; Purpose:    Event procedure for WM_GETMINMAXINFO message.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam -> MINMAXINFO.
; Return:     xax = 0.

Method Application.OnGetMinMaxInfo, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke DpiMinSize, [xsi].hWnd, lParam, MIN_WIDTH, MIN_HEIGHT
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnIdle
; Purpose:    Draw the next picture when no message waits.
; Arguments:  Arg1: Idle count.
; Return:     eax = TRUE: call it again.

Method Application.OnIdle, uses xsi, xCount:XWORD
  local dWait:DWORD

  SetObject xsi
  .if [xsi].hWnd == 0
    xor eax, eax
    ExitMethod
  .endif
  .if $invoke(IsIconic, [xsi].hWnd) == FALSE
    movss xmm0, [xsi].r4RenderMs
    comiss xmm0, r4NoWait                               ;Too slow for each refresh: do not wait
    .if CARRY? && [xsi].bDirty != FALSE
      invoke DwmFlush                                   ;Wait for the screen refresh
      .if eax != S_OK
        invoke Sleep, 10                                ;No desktop composition
      .endif
    .endif
  .endif
  OCall xsi.NextPicture                                 ;The history goes on in a minimized window too
  .if eax != FALSE && [xsi].Camera.pPixels != NULL      ;Movements go on without a pause
    .if [xsi].bMoving != FALSE || [xsi].Land.bMoving != FALSE
      mov [xsi].bDirty, TRUE
    .endif
    mov eax, TRUE
    ExitMethod
  .endif
  mov dWait, 50                                         ;[ms]
  invoke MsgWaitForMultipleObjects, 0, NULL, FALSE, dWait, QS_ALLINPUT
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: wParam, virtual key.
;             Arg2: lParam, BIT30 = repetition.
; Return:     xax = 0.

Method Application.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, BYTE ptr wParam
  xor edi, edi                                          ;Command
  mov [xsi + xbx].$Obj(Application).bKeys, TRUE
  .if [xsi].dScreen == SCREEN_START
    .if ebx == VK_UP
      OCall xsi.StartStep, -1
    .elseif ebx == VK_DOWN
      OCall xsi.StartStep, 1
    .elseif ebx == VK_PRIOR || ebx == VK_NEXT
      OCall xsi.StartLines
      .if ebx == VK_PRIOR
        neg eax
      .endif
      OCall xsi.StartStep, eax
    .elseif ebx == VK_RETURN
      mov eax, DWORD ptr lParam
      .if !(eax & 40000000h)
        OCall xsi.UseRow
      .endif
    .endif
  .endif

  mov eax, DWORD ptr lParam
  .if !(eax & 40000000h)                                ;Not a repetition
    .if ebx == VK_F1
      mov edi, IDM_KEYS
    .elseif ebx == VK_F3
      mov edi, IDM_INFO
    .elseif ebx == VK_F11
      mov edi, IDM_FULL_SCREEN
    .elseif [xsi].dScreen == SCREEN_LAND
      .if ebx == VK_BACK
        mov edi, IDM_START
      .elseif ebx == VK_HOME
        mov edi, IDM_OVERVIEW
      .elseif ebx == "M" || ebx == VK_SPACE
        mov edi, IDM_MARK
      .elseif ebx == "L" || ebx == VK_TAB
        mov edi, IDM_LIST
      .elseif ebx == "H"
        mov edi, IDM_CONTRAST
      .elseif ebx == "G"
        mov edi, IDM_GROW
        .if [xsi].Land.r4GoalMode != 0
          mov edi, IDM_SIZE
        .endif
      .elseif ebx == VK_ESCAPE
        .if [xsi].bShowHelp != FALSE
          mov edi, IDM_KEYS
        .elseif [xsi].bShowList != FALSE
          mov edi, IDM_LIST
        .elseif [xsi].bFullScreen != FALSE
          mov edi, IDM_FULL_SCREEN
        .endif
      .endif
    .endif
    .if edi != 0
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, xdi, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnKeyUp, Application.OnSysKeyUp
; Purpose:    Event procedures for WM_KEYUP and WM_SYSKEYUP messages.
; Arguments:  Arg1: wParam, virtual key.
;             Arg2: lParam, not used.
; Return:     xax = 0.

Method Application.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(Application).bKeys, FALSE
  xor eax, eax
MethodEnd

Method Application.OnSysKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(Application).bKeys, FALSE
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnLButtonDown, Application.OnRButtonDown
; Purpose:    Event procedures for WM_LBUTTONDOWN and WM_RBUTTONDOWN messages.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, position.
; Return:     xax = 0.

MousePlace macro
  movsx eax, SWORD ptr lParam[0]
  mov [xsi].sdMouseX, eax
  movsx ecx, SWORD ptr lParam[2]
  mov [xsi].sdMouseY, ecx
endm

MouseDown macro Button_:req
  MousePlace
  mov [xsi].sdDownX, eax
  mov [xsi].sdDownY, ecx
  mov [xsi].bDragged, FALSE
  mov [xsi].bDirty, TRUE
  .if [xsi].dScreen == SCREEN_LAND
    OCall xsi.UpdateHover
    m2m [xsi].dPartDown, [xsi].dPartHover, eax
    OCall xsi.ListAt, [xsi].sdMouseX, [xsi].sdMouseY
    mov ecx, eax
    Scaled UPPER_BAR
    .if ecx == FALSE && SDWORD ptr eax <= [xsi].sdMouseY   ;Not in the upper bar
      mov [xsi].dDrag, Button_
      invoke SetCapture, [xsi].hWnd
    .endif
  .endif
endm

Method Application.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  MouseDown MK_LBUTTON
  xor eax, eax
MethodEnd

Method Application.OnRButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  MouseDown MK_RBUTTON
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message: click.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, position.
; Return:     Result of the ancestor.

Method Application.OnLButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dWasDrag:DWORD

  SetObject xsi
  MousePlace
  m2m dWasDrag, [xsi].dDrag, eax
  mov [xsi].dDrag, 0
  mov [xsi].bDirty, TRUE
  .if dWasDrag != 0
    invoke ReleaseCapture
  .endif
  .if [xsi].dScreen == SCREEN_START
    OCall xsi.StartRowAt, [xsi].sdMouseX, [xsi].sdMouseY
    .if eax != -1
      mov [xsi].sdRow, eax
      OCall xsi.UseRow
    .endif
  .elseif dWasDrag == 0 && [xsi].dPartDown != 0
    OCall xsi.UpdateHover
    mov ebx, [xsi].dPartHover
    .if ebx == [xsi].dPartDown
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, xbx, 0
    .endif
    mov [xsi].dPartDown, 0
  .elseif [xsi].bShowHelp != FALSE
    mov [xsi].bShowHelp, FALSE
  .elseif dWasDrag == MK_LBUTTON && [xsi].bDragged == FALSE
    OCall xsi.UpdateHover
    mov ebx, [xsi].Land.dHover
    .if ebx != -1
      mov [xsi].Land.dChosen, ebx
      mov [xsi].bShowList, TRUE
      OCall xsi.ChooseLane
      OCall xsi.ShowChecks
      .if [xsi].bOverview != FALSE
        OCall xsi.Overview, FALSE
      .endif
    .endif
  .endif
  ACall xsi.OnLButtonUp, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message.
; Arguments:  Arg1: wParam, MK_xxx.
;             Arg2: lParam, position.
; Return:     xax = 0.

Method Application.OnMouseMove, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local sdStepX:SDWORD, sdStepY:SDWORD, r4Meter:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Side:REAL4, r4Ahead:REAL4

  SetObject xsi
  m2m sdStepX, [xsi].sdMouseX, eax
  m2m sdStepY, [xsi].sdMouseY, eax
  MousePlace
  sub eax, sdStepX
  mov sdStepX, eax
  sub ecx, sdStepY
  mov sdStepY, ecx
  .if eax == 0 && ecx == 0                              ;Windows sends it also without a movement
    ACall xsi.OnMouseMove, wParam, lParam
    ExitMethod
  .endif
  .if [xsi].dScreen == SCREEN_START
    OCall xsi.StartRowAt, [xsi].sdMouseX, [xsi].sdMouseY
    .if eax != -1 && eax != [xsi].sdRow
      mov [xsi].sdRow, eax
      OCall xsi.StartStep, 0
    .endif
  .elseif [xsi].dDrag != 0
    .if [xsi].bDragged == FALSE
      for Axis, <X, Y>
        mov eax, [xsi].sdMouse&Axis
        sub eax, [xsi].sdDown&Axis
        .if SDWORD ptr eax > 4 || SDWORD ptr eax < -4   ;A click may shake a little [pixel]
          mov [xsi].bDragged, TRUE
        .endif
      endm
    .endif
    .if [xsi].bDragged != FALSE
      m2m [xsi].r4Follow, $CReal4(16.0), eax            ;The mouse needs a fast reaction
      .if [xsi].dDrag == MK_RBUTTON
        cvtsi2ss xmm0, sdStepX
        mulss xmm0, $CReal4(0.006)                      ;Radian per pixel
        addss xmm0, [xsi].r4GoalYaw
        movss [xsi].r4GoalYaw, xmm0
        cvtsi2ss xmm0, sdStepY
        mulss xmm0, $CReal4(0.005)                      ;The same for up and down
        addss xmm0, [xsi].r4GoalPitch
        Clamp $CReal4(0.1), $CReal4(1.52)               ;Between flat and straight down [radian]
        movss [xsi].r4GoalPitch, xmm0
      .else
        ;The landscape follows the mouse
        movss xmm0, [xsi].r4Dist
        addss xmm0, xmm0
        mulss xmm0, r4ViewTangent
        cvtsi2ss xmm1, [xsi].Camera.dSizeY
        divss xmm0, xmm1
        movss r4Meter, xmm0                             ;Meters per pixel
        SinCos [xsi].r4Pitch, r4Sin, r4Cos
        cvtsi2ss xmm0, sdStepX
        mulss xmm0, r4Meter
        movss r4Side, xmm0
        cvtsi2ss xmm0, sdStepY
        mulss xmm0, r4Meter
        movss xmm1, r4Sin
        maxss xmm1, $CReal4(0.3)                        ;Flat views: not too fast
        divss xmm0, xmm1
        movss r4Ahead, xmm0
        SinCos [xsi].r4Yaw, r4Sin, r4Cos
        ;Ahead = (sin, cos), right = (cos, -sin)
        movss xmm0, r4Ahead
        mulss xmm0, r4Sin
        movss xmm1, r4Side
        mulss xmm1, r4Cos
        subss xmm0, xmm1
        addss xmm0, [xsi].GoalFocus.r4X
        movss [xsi].GoalFocus.r4X, xmm0
        movss xmm0, r4Ahead
        mulss xmm0, r4Cos
        movss xmm1, r4Side
        mulss xmm1, r4Sin
        addss xmm0, xmm1
        addss xmm0, [xsi].GoalFocus.r4Z
        movss [xsi].GoalFocus.r4Z, xmm0
      .endif
      mov [xsi].bMoving, TRUE
      mov [xsi].bOverview, FALSE
    .endif
  .else
    mov ebx, [xsi].Land.dHover
    mov edi, [xsi].dPartHover
    OCall xsi.UpdateHover
    .if ebx != -1 || [xsi].Land.dHover != -1            ;The text follows the pointer
      mov [xsi].bDirty, TRUE
    .elseif edi != [xsi].dPartHover
      mov [xsi].bDirty, TRUE
    .endif
  .endif
  ACall xsi.OnMouseMove, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message: closer and farther away, or move the list.
; Arguments:  Arg1: wParam, rotation in the upper half.
;             Arg2: lParam, position on the screen.
; Return:     xax = 0.

Method Application.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local r4Factor:REAL4

  SetObject xsi
  movsx eax, SWORD ptr wParam[2]
  .if [xsi].dScreen == SCREEN_LAND
    cvtsi2ss xmm0, eax
    mulss xmm0, $CReal4(-0.00175)                       ;exp(-120*0.00175) = 0.81 per step of the wheel
    movss r4Factor, xmm0
    invoke LandPower, $CReal4(2.7182818), r4Factor      ;2.718 = e
    movss r4Factor, xmm0
    m2m [xsi].r4Follow, $CReal4(9.0), eax
    OCall xsi.Zoom, r4Factor, TRUE
  .else
    cdq
    mov ecx, -40                                        ;3 lines per step: WHEEL_DELTA/3
    idiv ecx
    OCall xsi.StartStep, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Not used.
; Return:     xax = 0.

Method Application.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  local PS:PAINTSTRUCT

  SetObject xsi
  invoke BeginPaint, [xsi].hWnd, addr PS
  OCall xsi.ShowPicture, xax
  invoke EndPaint, [xsi].hWnd, addr PS
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message: end of turning.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, position.
; Return:     xax = 0.

Method Application.OnRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  MousePlace
  .if [xsi].dDrag != 0
    mov [xsi].dDrag, 0
    invoke ReleaseCapture
  .endif
  mov [xsi].bDirty, TRUE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnSettingChange, Application.OnSysColorChange
; Purpose:    Event procedures for WM_SETTINGCHANGE and WM_SYSCOLORCHANGE messages: high contrast may
;             have been switched on or off or have other colors.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, not used.
; Return:     xax = result of WinPrimer, which informs the child windows.

Method Application.OnSettingChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ReadContrast
  OCall xsi.ShowChecks
  ACall xsi.OnSettingChange, wParam, lParam
MethodEnd

Method Application.OnSysColorChange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ReadContrast
  OCall xsi.ShowChecks
  ACall xsi.OnSysColorChange, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: wParam, SIZE_xxx.
;             Arg2: lParam, size.
; Return:     xax = 0.

Method Application.OnSize, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if DWORD ptr wParam != SIZE_MINIMIZED
    movzx ebx, WORD ptr lParam[0]
    movzx edi, WORD ptr lParam[2]
    .if ebx != 0 && edi != 0
      .if ebx != [xsi].Camera.dSizeX || edi != [xsi].Camera.dSizeY
        OCall [xsi].Camera::D3RasterCamera.SetSize, ebx, edi
        .if eax != FALSE
          OCall xsi.MakeFonts
          .if [xsi].bOverview != FALSE && [xsi].dScreen == SCREEN_LAND
            OCall xsi.Overview, TRUE
          .endif
          OCall xsi.DrawPicture                         ;The window is never empty
          invoke InvalidateRect, [xsi].hWnd, NULL, FALSE ;Windows would show only the new part of it
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OpenProgram
; Purpose:    Show the memory of a program.
; Arguments:  Arg1: Process ID.
; Return:     Nothing.

Method Application.OpenProgram, uses xbx xsi, dProcessId:DWORD
  local bWow:DWORD

  SetObject xsi
  OCall [xsi].Programs::MemList.FindPid, dProcessId
  .if xax == NULL
    OCall xsi.Say, $OfsCStr("This program is not running")
    ExitMethod
  .endif
  mov xbx, xax
if TARGET_BITNESS eq 32
  mov bWow, FALSE
  invoke GetCurrentProcess
  mov ecx, eax                                          ;eax is used for addr
  invoke IsWow64Process, ecx, addr bWow
  .if bWow != FALSE && [xbx].MEMPROGRAM.bWow64 == FALSE && !([xbx].MEMPROGRAM.r4Private & 80000000h)
    OCall xsi.Say, $OfsCStr("This is a 64 bit program: use the 64 bit version of MemView3D")
    ExitMethod
  .endif
endif
  invoke StrCopy, addr [xsi].cProgram, addr [xbx].MEMPROGRAM.cName
  OCall [xsi].Scan::MemScan.Open, dProcessId
  .if eax == FALSE
    OCall xsi.Say, $OfsCStr("Windows does not allow reading this program")
    ExitMethod
  .endif
  mov [xsi].dReadTick, $32($invoke(GetTickCount))
  mov [xsi].dScreen, SCREEN_LAND
  mov [xsi].Land.dHover, -1
  mov [xsi].Land.dChosen, -1
  m2z [xsi].r4Message
  OCall [xsi].Land::MemLand.Update, TRUE
  .if [xsi].bShowList != FALSE
    OCall xsi.ChooseLane
  .endif
  OCall xsi.Overview, TRUE
  OCall xsi.ShowChecks
  mov [xsi].bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Overview
; Purpose:    Show the whole landscape in the free part of the picture.
; Arguments:  Arg1: TRUE: without a flight.
; Return:     Nothing.
; Note:       Each corner needs a distance of |x|/tangent - z to be in the view. The largest one is used.

r4OvNearer          textequ   <$CReal4(70.0)>           ;[m]

Method Application.Overview, uses xbx xsi, bNow:DWORD
  local r4Sin:REAL4, r4Cos:REAL4, r4Down:REAL4, r4Level:REAL4, r4TanX:REAL4, r4TanUp:REAL4, r4TanDown:REAL4, r4Need:REAL4, Corner_:D3Vector, r4Far:REAL4
  local r4Free:REAL4, r4HalfX:REAL4, r4HalfZ:REAL4, r4Shift:REAL4

  SetObject xsi
  .if [xsi].Camera.dSizeY == 0
    ExitMethod
  .endif
  ;Direction: a little from the left, the sides of the ridges show the past. Nearest full turn
  fld [xsi].r4Yaw
  fsub $CReal4(0.42)                                    ;24 degrees [radian]
  fdiv $CReal4(6.28318531)                              ;2*pi
  frndint
  fmul $CReal4(6.28318531)
  fadd $CReal4(0.42)
  fstp [xsi].r4GoalYaw
  m2m [xsi].r4GoalPitch, $CReal4(0.80), eax             ;46 degrees [radian]
  SinCos [xsi].r4GoalYaw, r4Sin, r4Cos
  SinCos [xsi].r4GoalPitch, r4Down, r4Level

  ;Free part of the picture
  mov ebx, [xsi].Camera.dSizeX
  .if [xsi].bShowList != FALSE
    Scaled LIST_WIDTH
    sub ebx, eax
  .endif
  cvtsi2ss xmm0, ebx
  movss r4Free, xmm0
  cvtsi2ss xmm1, [xsi].Camera.dSizeY
  divss xmm0, xmm1
  mulss xmm0, r4ViewTangent
  movss xmm2, xmm0
  mulss xmm0, $CReal4(0.88)                             ;12 % for the times beside the ground
  movss r4TanX, xmm0
  movss xmm0, r4ViewTangent
  movss xmm1, xmm0
  mulss xmm0, $CReal4(0.86)                             ;14 % for the upper bar
  movss r4TanUp, xmm0
  mulss xmm1, $CReal4(0.70)                             ;30 % for the lower bar and the signs below the ground
  movss r4TanDown, xmm1

  movss xmm0, [xsi].Land.r4Width
  mulss xmm0, r4MtHalf
  movss r4HalfX, xmm0
  movss [xsi].GoalFocus.r4X, xmm0
  m2z [xsi].GoalFocus.r4Y
  movss xmm0, [xsi].Land.r4Depth
  mulss xmm0, r4MtHalf
  movss r4HalfZ, xmm0
  movss [xsi].GoalFocus.r4Z, xmm0
  ;Look at a point a little nearer than the middle: the near side needs more place in the picture
  movss xmm0, r4Sin
  mulss xmm0, r4OvNearer
  movss xmm1, [xsi].GoalFocus.r4X
  subss xmm1, xmm0
  movss [xsi].GoalFocus.r4X, xmm1
  movss xmm0, r4Cos
  mulss xmm0, r4OvNearer
  movss xmm1, [xsi].GoalFocus.r4Z
  subss xmm1, xmm0
  movss [xsi].GoalFocus.r4Z, xmm1
  m2m r4Need, $CReal4(100.0), eax
  xor ebx, ebx
  .while ebx < 8
    m2m Corner_.r4X, r4HalfX, eax
    .if ebx & 1
      xor Corner_.r4X, 80000000h
    .endif
    m2m Corner_.r4Z, r4HalfZ, eax
    .if ebx & 2
      xor Corner_.r4Z, 80000000h
    .endif
    m2z Corner_.r4Y
    .if ebx & 4
      m2m Corner_.r4Y, r4LdTop, eax
    .endif
    ;x = X*cos - Z*sin, ahead = X*sin + Z*cos
    movss xmm3, Corner_.r4X
    mulss xmm3, r4Cos
    movss xmm0, Corner_.r4Z
    mulss xmm0, r4Sin
    subss xmm3, xmm0
    movss xmm4, Corner_.r4X
    mulss xmm4, r4Sin
    movss xmm0, Corner_.r4Z
    mulss xmm0, r4Cos
    addss xmm4, xmm0
    addss xmm4, r4OvNearer
    ;z = ahead*level - Y*down, y = ahead*down + Y*level
    movss xmm0, xmm4
    mulss xmm0, r4Level
    movss xmm1, Corner_.r4Y
    mulss xmm1, r4Down
    subss xmm0, xmm1
    movss r4Far, xmm0
    mulss xmm4, r4Down
    movss xmm1, Corner_.r4Y
    mulss xmm1, r4Level
    addss xmm4, xmm1
    andps xmm3, OWORD ptr Mt16Abs
    divss xmm3, r4TanX
    movss r4Shift, xmm4
    andps xmm4, OWORD ptr Mt16Abs
    .if r4Shift & 80000000h                             ;Below the middle of the picture
      divss xmm4, r4TanDown
    .else
      divss xmm4, r4TanUp
    .endif
    maxss xmm3, xmm4
    subss xmm3, r4Far
    maxss xmm3, r4Need
    movss r4Need, xmm3
    inc ebx
  .endw
  m2m [xsi].r4GoalDist, r4Need, eax

  ;The list hides the right side: everything moves to the left by half of its width
  cvtsi2ss xmm0, [xsi].Camera.dSizeX
  subss xmm0, r4Free
  mulss xmm0, r4Need
  mulss xmm0, r4ViewTangent
  cvtsi2ss xmm1, [xsi].Camera.dSizeY
  divss xmm0, xmm1
  movss r4Shift, xmm0
  mulss xmm0, r4Cos
  addss xmm0, [xsi].GoalFocus.r4X
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, r4Shift
  mulss xmm0, r4Sin
  movss xmm1, [xsi].GoalFocus.r4Z
  subss xmm1, xmm0
  movss [xsi].GoalFocus.r4Z, xmm1

  m2m [xsi].r4Follow, $CReal4(4.5), eax                 ;Speed of the flight
  .if bNow != FALSE
    VCopy [xsi].Focus, [xsi].GoalFocus
    m2m [xsi].r4Dist, [xsi].r4GoalDist, eax
    m2m [xsi].r4Yaw, [xsi].r4GoalYaw, eax
    m2m [xsi].r4Pitch, [xsi].r4GoalPitch, eax
  .endif
  mov [xsi].bMoving, TRUE
  mov [xsi].bOverview, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PlaceCamera
; Purpose:    Set the camera from Focus, r4Dist, r4Yaw and r4Pitch.
; Arguments:  None.
; Return:     Nothing.

Method Application.PlaceCamera, uses xsi
  local AxisX:D3Vector, AxisY:D3Vector, AxisZ:D3Vector, r4Sin:REAL4, r4Cos:REAL4, r4Down:REAL4, r4Level:REAL4, r4Back:REAL4, r4Turn:REAL4, Target:D3Vector

  SetObject xsi
  m2m r4Turn, [xsi].r4Yaw, eax
  .if [xsi].dScreen == SCREEN_START
    m2m [xsi].Focus.r4X, $CReal4(600.0), eax            ;Middle of the empty land behind the start screen
    m2m [xsi].Focus.r4Y, $CReal4(160.0), eax
    m2m [xsi].Focus.r4Z, $CReal4(420.0), eax
    m2m [xsi].r4Dist, $CReal4(900.0), eax               ;Almost flat above it
    m2m [xsi].r4Pitch, $CReal4(0.12), eax
  .endif
  SinCos [xsi].r4Pitch, r4Down, r4Level
  SinCos r4Turn, r4Sin, r4Cos
  movss xmm0, r4Sin
  mulss xmm0, r4Level
  movss AxisZ.r4X, xmm0
  xorps xmm0, xmm0
  subss xmm0, r4Down
  movss AxisZ.r4Y, xmm0
  movss xmm0, r4Cos
  mulss xmm0, r4Level
  movss AxisZ.r4Z, xmm0
  m2m AxisX.r4X, r4Cos, eax
  m2z AxisX.r4Y
  xorps xmm0, xmm0
  subss xmm0, r4Sin
  movss AxisX.r4Z, xmm0
  VCross AxisY, AxisZ, AxisX
  xorps xmm0, xmm0
  subss xmm0, [xsi].r4Dist
  movss r4Back, xmm0
  VCopy Target, [xsi].Focus
  VMad [xsi].Camera.Displacement, Target, AxisZ, r4Back
  .if [xsi].dScreen == SCREEN_LAND                      ;Not below the ground
    movss xmm0, $CReal4(1.6)                            ;Height of a man [m]
    maxss xmm0, [xsi].Camera.Displacement.r4Y
    movss [xsi].Camera.Displacement.r4Y, xmm0
  .endif
  VCopy [xsi].Camera.VectronX.Vt, AxisX
  VCopy [xsi].Camera.VectronY.Vt, AxisY
  VCopy [xsi].Camera.VectronZ.Vt, AxisZ
  ;The haze begins behind the point the camera looks at
  movss xmm0, [xsi].r4Dist
  maxss xmm0, $CReal4(600.0)                            ;[m]
  movss [xsi].Camera.r4HazeStart, xmm0
  addss xmm0, $CReal4(4600.0)                           ;Behind the landscape everything fades into the horizon
  movss [xsi].Camera.r4HazeEnd, xmm0
  m2m [xsi].Camera.r4HazeLimit, $CReal4(9000.0), eax    ;The sky is behind this distance
  .if [xsi].bContrast != FALSE
    m2z [xsi].Camera.r4HazeEnd                          ;No haze
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Project
; Purpose:    Find the place of a point in the picture.
; Arguments:  Arg1-3: x, y, z.
;             Arg4: -> POINT.
; Return:     eax = FALSE if it is behind the camera.

Method Application.Project, uses xbx xsi, r4X:REAL4, r4Y:REAL4, r4Z:REAL4, pPoint:POINTER
  local Diff:D3Vector, r4Focal:REAL4

  SetObject xsi
  mov xbx, pPoint
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Axis
    subss xmm0, [xsi].Camera.Displacement.Axis
    movss Diff.Axis, xmm0
  endm
  VDot Diff, [xsi].Camera.VectronZ.Vt
  comiss xmm0, r4MtTwo
  .if CARRY?
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xsi].Camera.dSizeY
  shr eax, 1
  cvtsi2ss xmm1, eax
  divss xmm1, [xsi].Camera.r4ViewTan
  divss xmm1, xmm0
  movss r4Focal, xmm1
  VDot Diff, [xsi].Camera.VectronX.Vt
  mulss xmm0, r4Focal
  cvtss2si eax, xmm0
  mov ecx, [xsi].Camera.dSizeX
  shr ecx, 1
  add eax, ecx
  mov [xbx].POINT.x, eax
  VDot Diff, [xsi].Camera.VectronY.Vt
  mulss xmm0, r4Focal
  cvtss2si ecx, xmm0
  mov eax, [xsi].Camera.dSizeY
  shr eax, 1
  sub eax, ecx
  mov [xbx].POINT.y, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadContrast
; Purpose:    Use high contrast if Windows does. A choice in the menu is kept until Windows changes.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadContrast, uses xsi
  local Hc:HIGHCONTRAST

  SetObject xsi
  mov Hc.cbSize, sizeof(Hc)
  mov Hc.dwFlags, 0
  invoke SystemParametersInfo, SPI_GETHIGHCONTRAST, sizeof(Hc), addr Hc, 0
  mov eax, Hc.dwFlags
  and eax, HCF_HIGHCONTRASTON                           ;= TRUE
  .if eax != [xsi].bWinContrast
    mov [xsi].bWinContrast, eax
    mov [xsi].bContrast, eax
  .endif
  OCall xsi.SetColors
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadKeys
; Purpose:    Fly with the keys.
; Arguments:  None.
; Return:     Nothing.

KeyDown macro Key1:req, Key2:req                        ;;ZERO? = both are up
  mov al, [xsi].bKeys[Key1]
  or al, [xsi].bKeys[Key2]
endm

KeyPair macro Target:req, Plus1:req, Plus2:req, Minus1:req, Minus2:req
  KeyDown Plus1, Plus2
  .if !ZERO?
    movss xmm0, Target
    addss xmm0, r4MtOne
    movss Target, xmm0
  .endif
  KeyDown Minus1, Minus2
  .if !ZERO?
    movss xmm0, Target
    subss xmm0, r4MtOne
    movss Target, xmm0
  .endif
endm

Method Application.ReadKeys, uses xbx xsi
  local r4Side:REAL4, r4Ahead:REAL4, r4Turn:REAL4, r4High:REAL4, r4Speed:REAL4, r4Sin:REAL4, r4Cos:REAL4, bAny:DWORD

  SetObject xsi
  .if [xsi].dScreen != SCREEN_LAND
    ExitMethod
  .endif
  m2z r4Side
  m2z r4Ahead
  m2z r4Turn
  m2z r4High
  .if [xsi].bKeys[VK_CONTROL] == FALSE
    KeyPair r4Side, VK_RIGHT, "D", VK_LEFT, "A"
    KeyPair r4Ahead, VK_UP, "W", VK_DOWN, "S"
    KeyPair r4Turn, "E", "E", "Q", "Q"
    KeyPair r4High, VK_PRIOR, VK_SUBTRACT, VK_NEXT, VK_ADD
  .endif
  mov eax, r4Side
  or eax, r4Ahead
  or eax, r4Turn
  or eax, r4High
  and eax, 7FFFFFFFh
  .if eax == 0
    ExitMethod
  .endif

  m2m [xsi].r4Follow, $CReal4(9.0), eax                 ;Softer than the mouse
  mov [xsi].bMoving, TRUE
  mov [xsi].bOverview, FALSE
  movss xmm1, [xsi].r4Time
  movss xmm2, xmm1
  .if [xsi].bKeys[VK_SHIFT] != FALSE
    mulss xmm2, r4MtThree
  .endif
  movss r4Speed, xmm2
  movss xmm0, r4Turn
  mulss xmm0, xmm1
  mulss xmm0, $CReal4(1.7)                              ;Turn: radian per second
  addss xmm0, [xsi].r4GoalYaw
  movss [xsi].r4GoalYaw, xmm0
  .if r4High != 0
    movss xmm0, r4High
    mulss xmm0, r4Speed
    mulss xmm0, $CReal4(1.4)                            ;Factor 4 per second
    movss r4High, xmm0
    invoke LandPower, $CReal4(2.7182818), r4High        ;2.718 = e
    movss r4High, xmm0
    OCall xsi.Zoom, r4High, FALSE
  .endif

  ;Slow near the ground, fast high above it
  movss xmm0, [xsi].r4GoalDist
  addss xmm0, $CReal4(20.0)                             ;Speed: 85 % of the distance per second, but not 0
  mulss xmm0, $CReal4(0.85)
  mulss xmm0, r4Speed
  movss r4Speed, xmm0
  for Item, <r4Side, r4Ahead>
    movss xmm0, Item
    mulss xmm0, r4Speed
    movss Item, xmm0
  endm
  SinCos [xsi].r4Yaw, r4Sin, r4Cos
  movss xmm0, r4Ahead
  mulss xmm0, r4Sin
  movss xmm1, r4Side
  mulss xmm1, r4Cos
  addss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4X
  movss xmm1, [xsi].Land.r4Width
  addss xmm1, $CReal4(200.0)                            ;The view may leave the ground a little [m]
  minss xmm0, xmm1
  maxss xmm0, $CReal4(-200.0)
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, r4Ahead
  mulss xmm0, r4Cos
  movss xmm1, r4Side
  mulss xmm1, r4Sin
  subss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4Z
  movss xmm1, [xsi].Land.r4Depth
  addss xmm1, $CReal4(200.0)
  minss xmm0, xmm1
  maxss xmm0, $CReal4(-200.0)
  movss [xsi].GoalFocus.r4Z, xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadPrograms
; Purpose:    Read the list of the running programs again. The chosen line stays at its program.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadPrograms, uses xbx xsi
  local sdOld:SDWORD

  SetObject xsi
  mov [xsi].dReadTick, $32($invoke(GetTickCount))
  OCall [xsi].Programs::MemList.Read
  OCall [xsi].Programs::MemList.Filter, addr [xsi].cFind
  m2m sdOld, [xsi].sdRow, eax
  .if [xsi].dRowPid != 0 && sdOld != 0                  ;The first line stays the first one
    xor ebx, ebx
    .while ebx < [xsi].Programs.dShown
      OCall [xsi].Programs::MemList.GetShown, ebx
      mov eax, [xax].MEMPROGRAM.dPid
      .if eax == [xsi].dRowPid
        mov [xsi].sdRow, ebx
        mov eax, ebx                                    ;The view moves with the line
        sub eax, sdOld
        add [xsi].sdRowTop, eax
        .break
      .endif
      inc ebx
    .endw
  .endif
  OCall xsi.StartStep, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReleaseKeys
; Purpose:    Forget the pressed keys and buttons.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReleaseKeys, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].bKeys, 256
  .if [xsi].dDrag != 0
    mov [xsi].dDrag, 0
    invoke ReleaseCapture
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Say
; Purpose:    Show a message for some seconds.
; Arguments:  Arg1: -> Text, must stay in memory.
; Return:     Nothing.

Method Application.Say, uses xsi, pText:POINTER
  SetObject xsi
  m2m [xsi].pMessage, pText, xax
  m2m [xsi].r4Message, $CReal4(3.0), eax                ;[s]
  mov [xsi].bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetColors
; Purpose:    Set the colors of the texts, the panels and the landscape.
; Arguments:  None.
; Return:     Nothing.
; Note:       High contrast: the texts and panels get the colors of the theme of Windows. Without such a
;             theme they are black, white and yellow. The landscape is always shown on black.

;The color of a surface has red and blue in the other order than the color of a text
WinColor macro SysColor:req, Fields:vararg
  invoke GetSysColor, SysColor
  mov ecx, eax
  bswap ecx
  shr ecx, 8                                            ;;00BBGGRRh -> 00RRGGBBh
  for Item, <Fields>
    mov [xsi].Colors.Item, ecx
  endm
endm

WinText macro SysColor:req, Fields:vararg
  invoke GetSysColor, SysColor
  for Item, <Fields>
    mov [xsi].Colors.Item, eax
  endm
endm

Method Application.SetColors, uses xsi
  SetObject xsi
  mov dTextBack, -1
  .if [xsi].bContrast == FALSE
    invoke MemClone, addr [xsi].Colors, offset NormalColors, sizeof MEMCOLORS
    mov [xsi].Camera.dBackColor, 00182030h              ;Dark blue, seldom seen
  .else
    invoke MemClone, addr [xsi].Colors, offset ContrastColors, sizeof MEMCOLORS
    mov [xsi].Camera.dBackColor, 0
    mov dTextBack, 0
    .if [xsi].bWinContrast != FALSE
      WinColor COLOR_WINDOW, dPanel, dSignBack
      WinColor COLOR_WINDOWTEXT, dEdge, dSignEdge_
      WinColor COLOR_HIGHLIGHT, dLine, dHover
      WinColor COLOR_HOTLIGHT, dFocus, dSignMark
      WinText COLOR_WINDOWTEXT, dBright, dNormal, dSoft, dPlain
      WinText COLOR_HIGHLIGHTTEXT, dLineText, dHoverText
      WinText COLOR_HOTLIGHT, dGold, dAlert, dTitle
      mov dTextBack, $32($invoke(GetSysColor, COLOR_WINDOW))
    .endif
  .endif
  m2m [xsi].Land.bContrast, [xsi].bContrast, eax
  mov [xsi].bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Shade
; Purpose:    Fill a rectangle of the picture so that a little of the city can still be seen.
; Arguments:  Arg1-4: Left, top, width and height.
;             Arg5: Color, 00RRGGBBh.
; Return:     Nothing.

Method Application.Shade, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, sdCX:SDWORD, sdCY:SDWORD, dColor:DWORD
  SetObject xsi
  .if [xsi].Camera.pPixels != NULL
    for Axis, <X, Y>                                    ;Clip
      mov eax, sd&Axis
      .if SDWORD ptr eax < 0
        add sdC&Axis, eax
        mov sd&Axis, 0
        xor eax, eax
      .endif
      mov ecx, [xsi].Camera.dSize&Axis
      sub ecx, eax
      .if sdC&Axis > ecx
        mov sdC&Axis, ecx
      .endif
    endm
    .if [xsi].bContrast != FALSE
      Box sdX, sdY, sdCX, sdCY, dColor                  ;Nothing shines through
    .elseif sdCX > 0 && sdCY > 0
      mov eax, sdY
      imul eax, [xsi].Camera.dRowPixels
      add eax, sdX
      mov xbx, [xsi].Camera.pPixels
      lea xbx, [xbx + 4*xax]
      mov eax, dColor                                   ;7/8 of the color and 1/8 of the picture
      shr eax, 3
      and eax, 001F1F1Fh
      sub dColor, eax
      mov edx, [xsi].Camera.dRowPixels
      shl edx, 2
      .repeat
        mov xdi, xbx
        mov ecx, sdCX
        .repeat
          mov eax, DWORD ptr [xdi]
          shr eax, 3
          and eax, 001F1F1Fh
          add eax, dColor
          mov DWORD ptr [xdi], eax
          add xdi, 4
          dec ecx
        .until ZERO?
        add xbx, xdx
        dec sdCY
      .until ZERO?
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowChecks
; Purpose:    Update the menu.
; Arguments:  None.
; Return:     Nothing.

ShowCheck macro Id:req, Variable:req
  mov eax, [xsi].Variable
  .if eax != FALSE
    mov eax, MF_CHECKED
  .endif
  mov dState, eax
  invoke CheckMenuItem, xbx, Id, dState
endm

Method Application.ShowChecks, uses xbx xsi
  local dState:DWORD

  SetObject xsi
  mov xbx, $invoke(GetMenu, [xsi].hWnd)
  .if xbx == 0
    mov xbx, [xsi].hSavedMenu
  .endif
  ShowCheck IDM_LIST, bShowList
  ShowCheck IDM_INFO, bShowInfo
  ShowCheck IDM_CONTRAST, bContrast
  ShowCheck IDM_FULL_SCREEN, bFullScreen
  mov dState, IDM_SIZE
  .if [xsi].Land.r4GoalMode != 0
    mov dState, IDM_GROW
  .endif
  invoke CheckMenuRadioItem, xbx, IDM_SIZE, IDM_GROW, dState, MF_BYCOMMAND
  mov dState, MF_ENABLED
  .if [xsi].dScreen != SCREEN_LAND
    mov dState, MF_GRAYED
  .endif
  for Item, <IDM_START, IDM_OVERVIEW, IDM_LIST, IDM_MARK, IDM_SIZE, IDM_GROW>
    invoke EnableMenuItem, xbx, Item, dState
  endm
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowPicture
; Purpose:    Copy the picture to a device context.
; Arguments:  Arg1: Device context.
; Return:     Nothing.

Method Application.ShowPicture, uses xsi, hDC:HDC
  SetObject xsi
  .if [xsi].Camera.pPixels != NULL
    invoke BitBlt, hDC, 0, 0, [xsi].Camera.dSizeX, [xsi].Camera.dSizeY, [xsi].Camera.hDC, 0, 0, SRCCOPY
    invoke GdiFlush                                     ;The next picture is drawn without GDI
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowStart
; Purpose:    Go back to the list of the programs.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowStart, uses xsi
  SetObject xsi
  OCall xsi.ReleaseKeys
  OCall [xsi].Scan::MemScan.Close
  mov [xsi].dScreen, SCREEN_START
  mov [xsi].bShowHelp, FALSE
  mov [xsi].cFind[0], 0
  mov [xsi].bMoving, FALSE
  mov [xsi].Land.bMoving, FALSE
  mov [xsi].sdRow, 0
  mov [xsi].sdRowTop, 0
  OCall xsi.ReadPrograms
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartLines
; Purpose:    Number of lines that have a place on the start screen.
; Arguments:  None.
; Return:     eax = number, at least 1.

Method Application.StartLines, uses xbx xsi
  SetObject xsi
  Scaled START_LINE
  mov ebx, eax
  Scaled START_TOP + 46                                 ;46 for the text at the lower edge
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov eax, ecx
  .if SDWORD ptr eax < ebx
    mov eax, ebx
  .endif
  xor edx, edx
  div ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartRowAt
; Purpose:    Find the line of the start screen at a point.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = line, -1 = none.

Method Application.StartRowAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  Scaled 640                                            ;Width of the list
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, eax
  sar ecx, 1
  add eax, ecx
  .if sdX >= ecx && sdX < eax
    Scaled START_TOP
    mov ebx, sdY
    sub ebx, eax
    .if SDWORD ptr ebx >= 0
      Scaled START_LINE
      mov ecx, eax
      mov eax, ebx
      xor edx, edx
      div ecx
      mov ebx, eax
      OCall xsi.StartLines
      .if ebx < eax
        mov eax, ebx
        add eax, [xsi].sdRowTop
        .if eax < [xsi].Programs.dShown
          ExitMethod
        .endif
      .endif
    .endif
  .endif
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartStep
; Purpose:    Move the chosen line of the start screen. The list follows it.
; Arguments:  Arg1: Number of lines.
; Return:     Nothing.

Method Application.StartStep, uses xsi, sdStep:SDWORD
  SetObject xsi
  mov [xsi].bDirty, TRUE
  mov eax, [xsi].sdRow
  add eax, sdStep
  mov ecx, [xsi].Programs.dShown
  .if SDWORD ptr eax >= ecx
    lea eax, [xcx - 1]
  .endif
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov [xsi].sdRow, eax
  OCall xsi.StartLines
  mov ecx, [xsi].sdRow
  inc ecx
  sub ecx, eax                                          ;Lowest possible first line
  .if SDWORD ptr ecx > [xsi].sdRowTop
    mov [xsi].sdRowTop, ecx
  .endif
  mov ecx, [xsi].sdRow
  .if SDWORD ptr ecx < [xsi].sdRowTop
    mov [xsi].sdRowTop, ecx
  .endif
  mov ecx, [xsi].Programs.dShown
  sub ecx, eax                                          ;No empty lines at the end
  .if SDWORD ptr ecx < 0
    xor ecx, ecx
  .endif
  .if SDWORD ptr ecx < [xsi].sdRowTop
    mov [xsi].sdRowTop, ecx
  .endif
  .if [xsi].Programs.dShown != 0
    OCall [xsi].Programs::MemList.GetShown, [xsi].sdRow
    m2m [xsi].dRowPid, [xax].MEMPROGRAM.dPid, ecx
  .endif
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
  c2m WC.lpszMenuName, $OfsCStr("MENU_APP"), xax
  c2m WC.lpszClassName, offset szMemApp, xax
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
    ;Remember the window, then remove frame and menu
    mov [xsi].Placement.length_, sizeof WINDOWPLACEMENT
    invoke GetWindowPlacement, xbx, addr [xsi].Placement
    mov [xsi].dSavedDpi, $32($invoke(DpiGetForWindow, xbx))
    invoke GetWindowLongPtr, xbx, GWL_STYLE
    mov [xsi].xSavedStyle, xax
    invoke GetMenu, xbx
    mov [xsi].hSavedMenu, xax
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
    invoke SetMenu, xbx, NULL
    mov eax, DWORD ptr [xsi].xSavedStyle                ;Upper half of xax = 0
    and eax, not WS_OVERLAPPEDWINDOW
    or eax, WS_POPUP
    invoke SetWindowLongPtr, xbx, GWL_STYLE, xax
    invoke SetWindowPos, xbx, HWND_TOP, Mi.rcMonitor.left, Mi.rcMonitor.top, sdWidth, sdHeight, \
                         SWP_FRAMECHANGED or SWP_NOOWNERZORDER
  .else
    mov [xsi].bFullScreen, FALSE
    invoke SetWindowLongPtr, xbx, GWL_STYLE, [xsi].xSavedStyle
    invoke SetMenu, xbx, [xsi].hSavedMenu
    mov [xsi].bRestore, TRUE
    invoke DpiRestoreWindow, xbx, addr [xsi].Placement, [xsi].dSavedDpi
    mov [xsi].bRestore, FALSE
    invoke SetWindowPos, xbx, NULL, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOZORDER or \
                         SWP_NOOWNERZORDER or SWP_FRAMECHANGED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UpdateHover
; Purpose:    Find what is below the pointer.
; Arguments:  None.
; Return:     Nothing.

Method Application.UpdateHover, uses xbx xdi xsi
  local dSign:DWORD

  SetObject xsi
  mov [xsi].Land.dHover, -1
  mov [xsi].dPartHover, 0
  .if [xsi].dScreen == SCREEN_LAND && [xsi].Camera.dSizeY != 0
    mov ebx, [xsi].sdMouseX
    mov edi, [xsi].sdMouseY
    ;Buttons of the upper bar
    xor ecx, ecx
    lea xdx, [xsi].Parts
    .while ecx < [xsi].dParts
      .if SDWORD ptr ebx >= [xdx].SCREENPART.Place.left && SDWORD ptr ebx < [xdx].SCREENPART.Place.right && \
          SDWORD ptr edi >= [xdx].SCREENPART.Place.top && SDWORD ptr edi < [xdx].SCREENPART.Place.bottom
        m2m [xsi].dPartHover, [xdx].SCREENPART.dAction, eax
      .endif
      add xdx, sizeof SCREENPART
      inc ecx
    .endw
    OCall xsi.ListAt, ebx, edi
    .if eax != FALSE
      ExitMethod
    .endif
    Scaled UPPER_BAR
    mov ecx, [xsi].Camera.dSizeY
    sub ecx, edi
    mov edx, eax
    shr edx, 1                                          ;Bar with the colors
    .if SDWORD ptr edi < eax || SDWORD ptr ecx < edx
      ExitMethod
    .endif
    ;A sign stands for its lane, at the present
    mov dSign, 0
    .while TRUE
      mov eax, dSign
      .break .if eax >= [xsi].dSigns
      imul eax, eax, sizeof RECT
      lea xcx, [xsi].SignRects
      add xcx, xax
      .if SDWORD ptr ebx >= [xcx].RECT.left && SDWORD ptr ebx < [xcx].RECT.right && \
          SDWORD ptr edi >= [xcx].RECT.top && SDWORD ptr edi < [xcx].RECT.bottom
        mov eax, dSign
        m2m [xsi].Land.dHover, [xsi + sizeof(DWORD)*xax].$Obj(Application).SignLanes, ecx
        mov [xsi].Land.dHoverRow, 0
        ExitMethod
      .endif
      inc dSign
    .endw
    OCall [xsi].Land::MemLand.Pick, addr [xsi].Camera, ebx, edi
    mov [xsi].Land.dHover, eax
    m2m [xsi].Land.dHoverRow, [xsi].Land.dHitRow, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UseRow
; Purpose:    Open the program of the chosen line.
; Arguments:  None.
; Return:     Nothing.

Method Application.UseRow, uses xsi
  SetObject xsi
  mov eax, [xsi].sdRow
  .if eax < [xsi].Programs.dShown
    OCall [xsi].Programs::MemList.GetShown, eax
    OCall xsi.OpenProgram, [xax].MEMPROGRAM.dPid
  .else
    OCall xsi.Say, $OfsCStr("No program has this name")
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Zoom
; Purpose:    Go closer or farther away.
; Arguments:  Arg1: Factor for the distance.
;             Arg2: TRUE: toward the point below the mouse.
; Return:     Nothing.

Method Application.Zoom, uses xsi, r4Factor:REAL4, bPoint:DWORD
  local r4Rest:REAL4

  SetObject xsi
  movss xmm0, [xsi].r4GoalDist
  mulss xmm0, r4Factor
  Clamp $CReal4(8.0), $CReal4(3200.0)                   ;Nearest and farthest view [m]
  movss xmm1, xmm0
  divss xmm1, [xsi].r4GoalDist
  movss [xsi].r4GoalDist, xmm0
  movss xmm0, r4MtOne
  subss xmm0, xmm1
  movss r4Rest, xmm0                                    ;Part of the way to the point
  .if bPoint != FALSE
    OCall [xsi].Land::MemLand.Pick, addr [xsi].Camera, [xsi].sdMouseX, [xsi].sdMouseY
    .if [xsi].Land.bHit != FALSE
      for Axis, <X, Z>
        movss xmm0, [xsi].Land.Hit.r4&Axis
        subss xmm0, [xsi].GoalFocus.r4&Axis
        mulss xmm0, r4Rest
        addss xmm0, [xsi].GoalFocus.r4&Axis
        movss [xsi].GoalFocus.r4&Axis, xmm0
      endm
      movss xmm0, [xsi].Land.Hit.r4Y
      subss xmm0, [xsi].GoalFocus.r4Y
      movss xmm1, r4Rest
      andps xmm1, OWORD ptr Mt16Abs
      minss xmm1, r4MtOne
      mulss xmm0, xmm1
      addss xmm0, [xsi].GoalFocus.r4Y
      xorps xmm1, xmm1
      maxss xmm0, xmm1
      movss [xsi].GoalFocus.r4Y, xmm0
    .endif
  .endif
  mov [xsi].bMoving, TRUE
  mov [xsi].bOverview, FALSE
MethodEnd

