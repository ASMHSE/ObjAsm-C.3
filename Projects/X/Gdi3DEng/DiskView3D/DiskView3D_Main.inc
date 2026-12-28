; ==================================================================================================
; Title:      DiskView3D_Main.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    ObjAsm DiskView3D Application: window, inputs, movement, signs, list and search.
; Notes:      - The files are only shown. The only actions with a file are "open", like a double click
;               in the Explorer, "Show in Explorer" and "Copy path".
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

SCREEN_START        equ   0                             ;List of the drives
SCREEN_CITY         equ   1

DRIVE_COUNT         equ   26                            ;A: to Z:
ROOT_CHARS          equ   1024
SIGN_COUNT          equ   60
HELP_COUNT          equ   21
BUTTON_COUNT        equ   6                             ;Buttons in the upper bar
CRUMB_COUNT         equ   12                            ;Folders of the path in the upper bar
PART_COUNT          equ   20                            ;Places of the upper bar that can be clicked
PART_NODE           equ   80000000h                     ;The place stands for a folder, not for a command
TYPE_WAIT           equ   250                           ;Search begins after the last key [ms]
SIZE_WAIT           equ   3000                          ;Only the size of a file has changed [ms]
BUILD_WAIT          equ   700                           ;Time between layouts while reading [ms]
LIST_WIDTH          equ   340                           ;At a picture height of 720 pixels
LIST_TOP            equ   98
LIST_LINE           equ   26
UPPER_BAR           equ   62
LOWER_BAR           equ   30
DRIVE_LINE          equ   60
DRIVE_TOP           equ   196

;Colors of the texts and panels, see Application.SetColors
DISKCOLORS struc
  dPanel        DWORD     ?                             ;00RRGGBBh, for FillBox: background
  dEdge         DWORD     ?                             ;Border of the panels
  dLine         DWORD     ?                             ;Chosen line or button
  dHover        DWORD     ?                             ;Line or button below the pointer
  dFocus        DWORD     ?                             ;Border of the active field, bars
  dRule         DWORD     ?                             ;Background of the bars in the list
  dSlider       DWORD     ?                             ;Visible part of the list
  dGauge        DWORD     ?                             ;Background of the bars of the drives
  dGaugeFull    DWORD     ?                             ;Bar of a drive that is almost full
  dFolderSign   DWORD     ?                             ;Signs of the folders and files
  dFolderEdge   DWORD     ?
  dFileSign     DWORD     ?
  dFileEdge     DWORD     ?
  dSignMark     DWORD     ?                             ;Border of the sign below the pointer
  dCross        DWORD     ?                             ;Middle of the picture for the controller
  dBright       DWORD     ?                             ;00BBGGRRh, for GDI: texts
  dNormal       DWORD     ?
  dSoft         DWORD     ?
  dGold         DWORD     ?
  dLineText     DWORD     ?                             ;On dLine
  dHoverText    DWORD     ?                             ;On dHover
  dAlert        DWORD     ?                             ;Messages
  dTitle        DWORD     ?                             ;Start screen
  dPlain        DWORD     ?
DISKCOLORS ends

DRIVEINFO struc
  cRoot         CHR       4 dup(?)                      ;"C:\"
  cLabel        CHR       36 dup(?)
  qTotal        QWORD     ?
  qFree         QWORD     ?
  bKnown        DWORD     ?                             ;Sizes are valid
  dUnused       DWORD     ?
DRIVEINFO ends

SCREENPART struc
  Place         RECT      {}
  dAction       DWORD     ?                             ;IDM_xxx, or PART_NODE and the number of a folder
  dUnused       DWORD     ?
SCREENPART ends

SCREENBUTTON struc
  pText         POINTER   ?
  xCommand      XWORD     ?
SCREENBUTTON ends

DISKSIGN struc
  dBlock        DWORD     ?
  r4Weight      REAL4     ?
  sdX           SDWORD    ?
  sdY           SDWORD    ?
  r4Way         REAL4     ?                             ;Distance to the camera
  dUnused       DWORD     ?
DISKSIGN ends

CStr szDiskApp, "OAC_DiskView3D"

;Distance in pixels at 96 DPI, adapted to the DPI of the window. A variable, so it can be used like one
$Px macro Pixels:req
  exitm <[xsi].dPixels[(Pixels)*sizeof(DWORD)]>
endm

Object Application, ApplicationID, SdiApp               ;Single Document Interface App.
  StaticMethod      AskFolder
  StaticMethod      BlockText,    DWORD, POINTER, POINTER, POINTER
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
  StaticMethod      DrawUpperBar
  StaticMethod      FlyTo,        DWORD
  StaticMethod      Go,           DWORD
  StaticMethod      GoTop
  StaticMethod      GoUp
  RedefineMethod    Init
  StaticMethod      ListAt,       SDWORD, SDWORD
  StaticMethod      ListStep,     SDWORD
  StaticMethod      MakeFonts
  StaticMethod      NextPicture
  RedefineMethod    OnGetMinMaxInfo, WPARAM, LPARAM
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnLButtonUp,  WPARAM, LPARAM
  RedefineMethod    OnMouseMove,  WPARAM, LPARAM
  RedefineMethod    OnSize,       WPARAM, LPARAM
  RedefineMethod    OnSettingChange,  WPARAM, LPARAM
  RedefineMethod    OnSysColorChange, WPARAM, LPARAM
  StaticMethod      OpenFolder,   POINTER
  StaticMethod      Overview,     DWORD
  StaticMethod      PadKey,       DWORD
  StaticMethod      PlaceCamera
  StaticMethod      Popup,        DWORD, SDWORD, SDWORD
  StaticMethod      ReadDrives
  StaticMethod      ReadKeys
  StaticMethod      ReadPad
  StaticMethod      Refresh,      DWORD
  StaticMethod      ReleaseKeys
  StaticMethod      ReadContrast
  StaticMethod      Say,          POINTER
  StaticMethod      SetColors
  StaticMethod      Shade,        SDWORD, SDWORD, SDWORD, SDWORD, DWORD
  StaticMethod      ShowChecks
  StaticMethod      ShowPicture,  HDC
  StaticMethod      ShowStart
  StaticMethod      StartRow
  StaticMethod      StartRowAt,   SDWORD, SDWORD
  StaticMethod      Startup
  StaticMethod      ToggleFullScreen
  StaticMethod      UpdateDisk
  StaticMethod      UpdateHover
  StaticMethod      UseNode,      DWORD, DWORD
  StaticMethod      Zoom,         REAL4, DWORD

  VirtualEvent      OnActivate,   WM_ACTIVATE
  VirtualEvent      OnChar,       WM_CHAR
  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnDpiChanged, WM_DPICHANGED
  VirtualEvent      OnDropFiles,  WM_DROPFILES
  VirtualEvent      OnEnterMenu,  WM_ENTERMENULOOP
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButtonDbl, WM_LBUTTONDBLCLK
  VirtualEvent      OnLButtonDown, WM_LBUTTONDOWN
  VirtualEvent      OnMouseWheel, WM_MOUSEWHEEL
  VirtualEvent      OnPaint,      WM_PAINT
  VirtualEvent      OnRButtonDown, WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,  WM_RBUTTONUP
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP

  Embed     Scene,  D3Scene                             ;D3Engine objects of the application
  Embed     Camera, D3RasterCamera
  Embed     Tree,   DiskTree
  Embed     City,   DiskCity
  Embed     Updates, DiskUpdate                         ;Changes on the disk
  Embed     Pad,    XInputPad                           ;Game controller
  Embed     Menus,  DiskMenu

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
  DefineVariable    dRow,         DWORD,    0           ;Line of the start screen
  DefineVariable    dDrives,      DWORD,    0
  DefineVariable    Drives,       DRIVEINFO,  DRIVE_COUNT dup({})

  DefineVariable    Focus,        D3Vector, {}          ;The camera looks at this point
  DefineVariable    r4Dist,       REAL4,    1000.0      ;  from this distance [m]
  DefineVariable    r4Yaw,        REAL4,    0.0         ;  and direction [rad]
  DefineVariable    r4Pitch,      REAL4,    0.8         ;Down is positive
  DefineVariable    GoalFocus,    D3Vector, {}
  DefineVariable    r4GoalDist,   REAL4,    1000.0
  DefineVariable    r4GoalYaw,    REAL4,    0.0
  DefineVariable    r4GoalPitch,  REAL4,    0.8
  DefineVariable    r4Follow,     REAL4,    9.0         ;Speed of the camera [1/s]
  DefineVariable    r4Ground,     REAL4,    0.0         ;Height of the district below Focus
  DefineVariable    bMoving,      DWORD,    FALSE

  DefineVariable    sdMouseX,     SDWORD,   0
  DefineVariable    sdMouseY,     SDWORD,   0
  DefineVariable    sdDownX,      SDWORD,   0
  DefineVariable    sdDownY,      SDWORD,   0
  DefineVariable    dDrag,        DWORD,    0           ;MK_LBUTTON or MK_RBUTTON
  DefineVariable    bDragged,     DWORD,    FALSE       ;The mouse was moved with the button down
  DefineVariable    dSigns,       DWORD,    0           ;Signs of the last picture, for the mouse
  DefineVariable    SignRects,    RECT,     SIGN_COUNT dup({})
  DefineVariable    SignBlocks,   DWORD,    SIGN_COUNT dup(0)
  DefineVariable    dParts,       DWORD,    0           ;Places of the upper bar, for the mouse
  DefineVariable    Parts,        SCREENPART, PART_COUNT dup({})
  DefineVariable    dPartHover,   DWORD,    0           ;Action below the pointer, 0 = none
  DefineVariable    dPartDown,    DWORD,    0           ;Action where the button was pressed
  DefineVariable    dClicked,     DWORD,    -1          ;File of the last click
  DefineVariable    bPad,         DWORD,    FALSE       ;A game controller is connected
  DefineVariable    bPadLook,     DWORD,    FALSE       ;The middle of the picture is the pointer
  DefineVariable    bPadMove,     DWORD,    FALSE
  DefineVariable    dPadStick,    DWORD,    0

  DefineVariable    bFind,        DWORD,    FALSE       ;The name for the search is typed
  DefineVariable    bFindLater,   DWORD,    FALSE       ;The name has changed
  DefineVariable    dFindTick,    DWORD,    0
  DefineVariable    cFind,        CHR,      DISK_FIND_CHARS + 2 dup(0)
  DefineVariable    sdListTop,    SDWORD,   0           ;First line of the list
  DefineVariable    sdListSel,    SDWORD,   -1
  DefineVariable    sdListHover,  SDWORD,   -1          ;Line below the pointer

  DefineVariable    bWasReading,  DWORD,    FALSE
  DefineVariable    bWatch,       DWORD,    TRUE        ;Follow the changes on local drives
  DefineVariable    dChanges,     DWORD,    0           ;APPLY_xxx, the city does not show them yet
  DefineVariable    bRootGone,    DWORD,    FALSE       ;The folder that was shown was deleted
  DefineVariable    dBuildTick,   DWORD,    0
  DefineVariable    dBuildWait,   DWORD,    BUILD_WAIT
  DefineVariable    dDrawTick,    DWORD,    0
  DefineVariable    pMessage,     POINTER,  NULL
  DefineVariable    r4Message,    REAL4,    0.0         ;Time to show it [s]
  DefineVariable    r4Mark,       REAL4,    0.0         ;Time the arrow moves [s]

  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    dPixels,      DWORD,    PIXEL_COUNT dup(0) ;0 to 40 pixels in the DPI of the window, see $Px
  DefineVariable    Colors,       DISKCOLORS, {}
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
  DefineVariable    cRoot,        CHR,      ROOT_CHARS dup(0) ;Folder that was read
  DefineVariable    bKeys,        BYTE,     256 dup(FALSE)
ObjectEnd

.const
NormalColors      DISKCOLORS  {00141A26h, 00344460h, 00304A70h, 00263550h, 0060A0F0h, 00263248h, 00506888h, 00344058h, \
                              00F09050h, 00203252h, 004C6A98h, 001A1E26h, 004A5468h, 00FFD66Eh, 00FFFFFFh, \
                              00FFFFFFh, 00EEE4DEh, 00CCBCB0h, 006ED6FFh, 006ED6FFh, 00FFFFFFh, 0088B0FFh, \
                              0046CEFFh, 00F4EAE6h}
;High contrast without a theme of Windows: black and white, yellow for important texts
ContrastColors    DISKCOLORS  {00000000h, 00FFFFFFh, 00FFFFFFh, 000046A0h, 00FFFF00h, 00000000h, 00FFFFFFh, 00000000h, \
                              00FFFF00h, 00000000h, 00FFFFFFh, 00000000h, 00FFFFFFh, 00FFFF00h, 00FFFFFFh, \
                              00FFFFFFh, 00FFFFFFh, 00FFFFFFh, 0000FFFFh, 00000000h, 00FFFFFFh, 0000FFFFh, \
                              0000FFFFh, 00FFFFFFh}

r4MaxStep         REAL4     0.05                        ;Longest time step of a picture [s]
r4Average         REAL4     0.1
r8Thousand        REAL8     1000.0
r4NoWait          REAL4     13.0                        ;Slower pictures do not wait for the screen [ms]
r4ViewTangent     REAL4     0.55                        ;Half of the view angle, vertical: 29 degrees

CStr szTexPlain,  "TEX_PLAIN"
CStr szType0,     "Other"
CStr szType1,     "Pictures"
CStr szType2,     "Videos"
CStr szType3,     "Music"
CStr szType4,     "Documents"
CStr szType5,     "Programs"
CStr szType6,     "Source code"
CStr szType7,     "Archives"
CStr szType8,     "Folders"
CStr szAge0,      "Last week"
CStr szAge1,      "Last month"
CStr szAge2,      "Last year"
CStr szAge3,      "Last 5 years"
CStr szAge4,      "Older"
CStr szHelp0,     "Mouse"
CStr szHelp1,     "Click on a district or sign|Go into the folder"
CStr szHelp2,     "Double click|Open the file"
CStr szHelp3,     "Right click|Show in Explorer, copy path"
CStr szHelp4,     "Wheel|Closer, farther away"
CStr szHelp5,     "Left button, move|Move the city"
CStr szHelp6,     "Right button, move|Turn and tilt"
CStr szHelp7,     "Keyboard"
CStr szHelp8,     "Backspace|Folder above"
CStr szHelp9,     "Ctrl+Home|Back to the first level"
CStr szHelp10,    "Home|See everything"
CStr szHelp11,    "Arrows, W A S D|Fly, faster with Shift"
CStr szHelp12,    "Q, E|Turn"
CStr szHelp13,    "Page up, down|Higher, lower"
CStr szHelp14,    "L|List of the largest files"
CStr szHelp15,    "C, H|Color by type or age, high contrast"
CStr szHelp16,    "Ctrl+F|Search a name, Enter: next one"
CStr szHelp20,    "F5|Read this folder again, with Ctrl everything"
CStr szHelp17,    "Controller"
CStr szHelp18,    "Sticks, LT, RT|Fly"
CStr szHelp19,    "A, B, X, Y|Folder, back, color, list"
CStr szButton0,   "Up"
CStr szButton1,   "Overview"
CStr szButton2,   "List"
CStr szButton3,   "Search"
CStr szButton4,   "Color: type"
CStr szButton5,   "Help"
CStr szColorAge,  "Color: age"
CStr szArrow,     203Ah                                   ;Small arrow between the folders of the path
CStr szPoints,    2026h                                   ;Three points
align @WordSize
TextureNames      POINTER   offset szTexPlain
TypeNames         POINTER   offset szType0, offset szType1, offset szType2, offset szType3
                  POINTER   offset szType4, offset szType5, offset szType6, offset szType7
                  POINTER   offset szType8
AgeNames          POINTER   offset szAge0, offset szAge1, offset szAge2, offset szAge3, offset szAge4
HelpLines         POINTER   offset szHelp0, offset szHelp1, offset szHelp2, offset szHelp3, offset szHelp4
                  POINTER   offset szHelp5, offset szHelp6, offset szHelp7, offset szHelp8, offset szHelp9
                  POINTER   offset szHelp10, offset szHelp11, offset szHelp12, offset szHelp13, offset szHelp14
                  POINTER   offset szHelp15, offset szHelp16, offset szHelp20, offset szHelp17, offset szHelp18, offset szHelp19
Buttons           SCREENBUTTON  {offset szButton0, IDM_UP}
                  SCREENBUTTON  {offset szButton1, IDM_OVERVIEW}
                  SCREENBUTTON  {offset szButton2, IDM_LIST}
                  SCREENBUTTON  {offset szButton3, IDM_FIND}
                  SCREENBUTTON  {offset szButton4, IDM_AGE}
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
; Procedure:  FormatSize
; Purpose:    Write a size like the Explorer does.
; Arguments:  Arg1: -> QWORD.
;             Arg2: -> Buffer, 32 characters.
; Return:     Nothing.

FormatSize proc uses xbx, pSize:POINTER, pBuffer:POINTER
  mov xbx, pSize
if TARGET_BITNESS eq 64
  invoke StrFormatByteSizeW, QWORD ptr [xbx], pBuffer, 32
else
  push 32
  push pBuffer
  push DWORD ptr [ebx + 4]
  push DWORD ptr [ebx]
  call StrFormatByteSizeW
endif
  ret
FormatSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FormatDate
; Purpose:    Write the date of a file.
; Arguments:  Arg1: -> FILETIME.
;             Arg2: -> Buffer, 32 characters.
; Return:     Nothing.

FormatDate proc uses xbx, pTime:POINTER, pBuffer:POINTER
  local ftLocal:FILETIME, stLocal:SYSTEMTIME

  mov xbx, pBuffer
  mov CHR ptr [xbx], 0
  mov xcx, pTime
  .if DWORD ptr [xcx + 4] != 0
    invoke FileTimeToLocalFileTime, pTime, addr ftLocal
    invoke FileTimeToSystemTime, addr ftLocal, addr stLocal
    .if eax != 0
      invoke GetDateFormat, LOCALE_USER_DEFAULT, DATE_SHORTDATE, addr stLocal, NULL, xbx, 32
    .endif
  .endif
  ret
FormatDate endp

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
; Purpose:    Convert a color of the city for FillBox.
; Arguments:  Arg1: -> CITYCOLOR.
; Return:     eax = 00RRGGBBh.

PackColor proc pColor:POINTER
  mov xcx, pColor
  xor edx, edx
  for Item, <r4Red, r4Green, r4Blue>
    movss xmm0, [xcx].CITYCOLOR.Item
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
; Method:     Application.AskFolder
; Purpose:    Let the user choose a folder and read it.
; Arguments:  None.
; Return:     Nothing.

Method Application.AskFolder, uses xbx xsi
  local Bi:BROWSEINFOW, cPath[ROOT_CHARS]:CHR

  SetObject xsi
  OCall xsi.ReleaseKeys
  invoke MemZero, addr Bi, sizeof Bi
  m2m Bi.hwndOwner, [xsi].hWnd, xax
  c2m Bi.lpszTitle, $OfsCStr("Which folder should be shown as a city?"), xax
  mov Bi.ulFlags, 51h                                   ;BIF_RETURNONLYFSDIRS, BIF_NEWDIALOGSTYLE, BIF_EDITBOX
  or Bi.ulFlags, 200h                                   ;BIF_NONEWFOLDERBUTTON
  invoke SHBrowseForFolderW, addr Bi
  .if xax != NULL
    mov xbx, xax
    mov cPath[0], 0
    invoke SHGetPathFromIDListW, xbx, addr cPath
    invoke CoTaskMemFree, xbx
    .if cPath[0] != 0
      OCall xsi.OpenFolder, addr cPath
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.BlockText
; Purpose:    Describe a block.
; Arguments:  Arg1: Number of the block.
;             Arg2: -> Buffer for the name, 300 characters.
;             Arg3: -> Buffer for the size, 300 characters.
;             Arg4: -> Buffer for more details, 300 characters.
; Return:     Nothing.

Method Application.BlockText, uses xbx xdi xsi, dBlock:DWORD, pTitle:POINTER, pDetail:POINTER, pMore:POINTER
  local cSize[32]:CHR, cDate[32]:CHR, cCount[32]:CHR, dCount:DWORD, dNode:DWORD, pName:POINTER, dShare:DWORD, dTenth:DWORD

  SetObject xsi
  mov xcx, pMore
  mov CHR ptr [xcx], 0
  imul eax, dBlock, sizeof CITYBLOCK
  mov xbx, [xsi].City.pBlocks
  add xbx, xax
  m2m dNode, [xbx].CITYBLOCK.dNode, eax
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov xdi, xax
  OCall [xsi].Tree::DiskTree.GetNodeName, dNode
  mov pName, xax
  .if [xbx].CITYBLOCK.dKind == KIND_REST
    mov eax, [xbx].CITYBLOCK.dRest
    and eax, 7FFFFFFFh
    mov dCount, eax
    invoke FormatCount, dCount, addr cCount
    invoke FormatSize, addr [xbx].CITYBLOCK.qRest, addr cSize
    invoke wsprintf, pTitle, $OfsCStr("%s small ones together"), addr cCount
    invoke StrCopy, pDetail, addr cSize
    invoke wsprintf, pMore, $OfsCStr("In %.200s"), pName
    ExitMethod
  .endif
  invoke wsprintf, pTitle, $OfsCStr("%.280s"), pName
  mov eax, [xdi].DISKNODE.dFlags
  .if eax & NODE_LOCKED
    invoke StrCopy, pDetail, $OfsCStr("Windows does not allow reading this folder")
    ExitMethod
  .elseif eax & NODE_LINK
    invoke StrCopy, pDetail, $OfsCStr("Link to another place, not counted")
    ExitMethod
  .endif
  invoke FormatSize, addr [xdi].DISKNODE.qSize, addr cSize
  invoke FormatDate, addr [xdi].DISKNODE.qTime, addr cDate
  .if [xdi].DISKNODE.dFlags & NODE_FOLDER
    invoke FormatCount, [xdi].DISKNODE.dFiles, addr cCount
    invoke wsprintf, pMore, $OfsCStr("%s files, newest: %s"), addr cCount, addr cDate
  .else
    mov eax, [xdi].DISKNODE.dFlags
    shr eax, 8                                          ;TYPE_xxx
    and eax, 0FFh
    lea xcx, TypeNames
    mov xcx, [xcx + sizeof(POINTER)*xax]
    invoke wsprintf, pMore, $OfsCStr("%s, %s"), xcx, addr cDate
  .endif
  ;Part of the folder that is shown
  invoke StrCopy, pDetail, addr cSize
  OCall [xsi].Tree::DiskTree.GetNode, [xsi].City.dRoot
  fild [xdi].DISKNODE.qSize
  fmul $CReal4(1000.0)
  fild [xax].DISKNODE.qSize
  fdivp st(1), st(0)
  fistp dShare
  mov eax, dShare
  .if eax <= 1000                                       ;Not if the folder has no size
    xor edx, edx
    mov ecx, 10
    div ecx
    mov dShare, eax
    mov dTenth, edx
    .if dShare == 0 && dTenth == 0
      invoke wsprintf, pDetail, $OfsCStr("%s, less than 0.1 %% of the city"), addr cSize
    .else
      invoke wsprintf, pDetail, $OfsCStr("%s, %u.%u %% of the city"), addr cSize, dShare, dTenth
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  DiskNodeMoved
; Purpose:    A file or folder has another number or was deleted. Called by DiskTree.
; Arguments:  Arg1: -> DiskTree.
;             Arg2: Old number.
;             Arg3: New number. Deleted: folder that contained it.
;             Arg4: TRUE = deleted.
; Return:     Nothing.
; Note:       The buildings are used until the next layout. What was deleted belongs to the small files
;             of the folder until then.

DiskNodeMoved proc uses xbx xdi xsi, pTree:POINTER, dOld:DWORD, dNew:DWORD, bGone:DWORD
  local dFlags:DWORD, dBlock:DWORD

  mov xcx, pTree
  mov xsi, [xcx].$Obj(DiskTree).pOwner                  ;-> Application
  mov eax, dOld
  .if bGone == FALSE
    mov eax, dNew                                       ;The content is already there
  .endif
  mov dBlock, eax
  OCall [xsi].$Obj(Application).Tree::DiskTree.GetNode, dBlock
  m2m dFlags, [xax].DISKNODE.dFlags, ecx
  m2m dBlock, [xax].DISKNODE.dBlock, ecx

  ;Folders that are read at the moment, and the queue
  xor ecx, ecx
  .while ecx < [xsi].$Obj(Application).Updates.dBatch
    mov eax, [xsi + sizeof(DWORD)*xcx].$Obj(Application).Updates.Batch
    .if eax == dOld
      mov eax, dNew
      .if bGone != FALSE
        mov eax, -1
      .endif
      mov [xsi + sizeof(DWORD)*xcx].$Obj(Application).Updates.Batch, eax
      .break
    .endif
    inc ecx
  .endw
  .if bGone == FALSE && dFlags & NODE_DIRTY
    OCall [xsi].$Obj(Application).Updates::DiskUpdate.Push, dNew
  .endif

  ;Building
  mov eax, dBlock
  .if eax < [xsi].$Obj(Application).City.dBlocks
    imul eax, eax, sizeof CITYBLOCK
    mov xbx, [xsi].$Obj(Application).City.pBlocks
    add xbx, xax
    mov eax, [xbx].CITYBLOCK.dNode
    .if eax == dOld && [xbx].CITYBLOCK.dKind != KIND_REST
      m2m [xbx].CITYBLOCK.dNode, dNew, eax
      .if bGone != FALSE && dBlock != 0
        mov [xbx].CITYBLOCK.dKind, KIND_REST
      .endif
      .if dFlags & NODE_FOLDER
        ;The small files of the folder
        mov edx, [xsi].$Obj(Application).City.dBlocks
        mov xbx, [xsi].$Obj(Application).City.pBlocks
        .while edx != 0
          mov eax, [xbx].CITYBLOCK.dNode
          .if eax == dOld && [xbx].CITYBLOCK.dKind == KIND_REST
            m2m [xbx].CITYBLOCK.dNode, dNew, eax
          .endif
          add xbx, sizeof CITYBLOCK
          dec edx
        .endw
      .endif
    .endif
  .endif

  ;Folder that is shown, marked and clicked things
  mov eax, dOld
  mov ecx, dNew
  .if eax == [xsi].$Obj(Application).City.dRoot
    mov [xsi].$Obj(Application).City.dRoot, ecx
    .if bGone != FALSE
      mov [xsi].$Obj(Application).bRootGone, TRUE
    .endif
  .endif
  .if bGone != FALSE
    mov ecx, -1
  .endif
  .if eax == [xsi].$Obj(Application).City.dMarked
    mov [xsi].$Obj(Application).City.dMarked, ecx
    .if ecx == -1
      m2z [xsi].$Obj(Application).r4Mark
    .endif
  .endif
  .if eax == [xsi].$Obj(Application).dClicked
    mov [xsi].$Obj(Application).dClicked, ecx
  .endif

  ;List of the largest files
  mov ecx, [xsi].$Obj(Application).Tree.dTop
  lea xbx, [xsi].$Obj(Application).Tree.Top_
  .while ecx != 0
    mov eax, [xbx].DISKTOP.dNode
    .if eax == dOld
      m2m [xbx].DISKTOP.dNode, dNew, eax
      .if bGone != FALSE
        .while ecx > 1                                  ;The others move up
          m2m [xbx].DISKTOP.dNode, [xbx + sizeof DISKTOP].DISKTOP.dNode, eax
          QCopy [xbx].DISKTOP.qSize, [xbx + sizeof DISKTOP].DISKTOP.qSize
          add xbx, sizeof DISKTOP
          dec ecx
        .endw
        dec [xsi].$Obj(Application).Tree.dTop
      .endif
      .break
    .endif
    add xbx, sizeof DISKTOP
    dec ecx
  .endw
  ret
DiskNodeMoved endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall [xsi].Updates::DiskUpdate.Done                  ;Ends the threads first
  OCall [xsi].Tree::DiskTree.Done
  for Item, <hTextFont, hBigFont, hHugeFont>
    .if [xsi].Item != 0
      invoke DeleteObject, [xsi].Item
    .endif
  endm
  OCall [xsi].Menus::DiskMenu.Done
  .if [xsi].bFullScreen != FALSE && [xsi].hSavedMenu != 0
    invoke DestroyMenu, [xsi].hSavedMenu                ;Not attached to the window
  .endif
  .if [xsi].bReady != FALSE
    OCall [xsi].Pad::XInputPad.Done
  .endif
  OCall [xsi].City::DiskCity.Done
  OCall [xsi].Camera::D3RasterCamera.Done
  OCall [xsi].Scene::D3Scene.Done
  invoke OleUninitialize
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawInfo
; Purpose:    Write everything that is in front of the city.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawInfo, uses xbx xdi xsi
  local cText[1200]:CHR, cSize[32]:CHR, cCount[32]:CHR, Rct:RECT, dMs10:DWORD, dTenth:DWORD, dWidth:DWORD, dHigh:DWORD
  local dEdge:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke SetBkMode, xbx, TRANSPARENT
  .if [xsi].dScreen == SCREEN_START
    OCall xsi.DrawStart
  .else
    .if [xsi].bShowHelp == FALSE
      OCall xsi.DrawSigns
    .endif
    OCall xsi.DrawUpperBar
    OCall xsi.DrawLegend
    .if [xsi].bFind != FALSE || [xsi].cFind[0] != 0
      ;Search
      Scaled 520
      mov dWidth, eax
      Scaled 38
      mov dHigh, eax
      FullRect 74
      mov eax, [xsi].Camera.dSizeX
      sub eax, dWidth
      sar eax, 1
      mov Rct.left, eax
      add eax, dWidth
      mov Rct.right, eax
      mov eax, Rct.top
      add eax, dHigh
      mov Rct.bottom, eax
      m2m dEdge, [xsi].Colors.dEdge, eax
      .if [xsi].bFind != FALSE
        m2m dEdge, [xsi].Colors.dFocus, eax ;Blue: the keys go into this field
      .endif
      OCall xsi.DrawPanel, Rct.left, Rct.top, dWidth, dHigh, dEdge
      mov eax, $Px(14)
      add Rct.left, eax
      sub Rct.right, eax
      invoke SelectObject, xbx, [xsi].hTextFont
      .if [xsi].cFind[0] == 0
        invoke WriteLine, xbx, $OfsCStr("Type a part of a name"), addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dSoft
      .else
        invoke wsprintf, addr cText, $OfsCStr("%s"), addr [xsi].cFind
        .if [xsi].bFind != FALSE
          invoke StrCat, addr cText, $OfsCStr("_")
        .endif
        invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dBright
      .endif
      .if [xsi].cFind[0] != 0 && [xsi].bFindLater == FALSE
        invoke FormatCount, [xsi].Tree.dFound, addr cCount
        invoke FormatSize, addr [xsi].Tree.qFoundSize, addr cSize
        invoke wsprintf, addr cText, $OfsCStr("%s found, %s"), addr cCount, addr cSize
        invoke WriteLine, xbx, addr cText, addr Rct, DT_RIGHT or DT_VCENTER, [xsi].Colors.dGold
      .endif
    .endif
    ;Path of the marked file or folder
    mov eax, [xsi].City.dMarked
    .if eax != -1 && eax != 0 && [xsi].bShowHelp == FALSE
      OCall [xsi].Tree::DiskTree.GetPath, [xsi].City.dMarked, addr cText, 1100
      .if eax != 0
        Scaled LOWER_BAR + 36
        mov ecx, [xsi].Camera.dSizeY
        sub ecx, eax
        mov dHigh, ecx
        OCall xsi.DrawNote, addr cText, FALSE, dHigh, [xsi].hTextFont, [xsi].Colors.dGold
      .endif
    .endif
    .if [xsi].bShowList != FALSE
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
      Scaled 150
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
    invoke wsprintf, addr cText, $OfsCStr("%u.%u ms, %u triangles, %u of %u blocks, %u entries, %u threads, picture %u"), \
                     dMs10, dTenth, [xsi].Camera.dTriCount, [xsi].City.dDrawn, [xsi].City.dBlocks, \
                     [xsi].Tree.dNodes, [xsi].Camera.dThreads, [xsi].dPictures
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
; Purpose:    Describe the block below the pointer.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawHover, uses xbx xdi xsi
  local cTitle[320]:CHR, cDetail[320]:CHR, cMore[320]:CHR, Rct:RECT, sdX:SDWORD, sdY:SDWORD, dWidth:DWORD, dHigh:DWORD
  local sdHalf:SDWORD, dBig:DWORD, dSmall:DWORD, dGap:DWORD, dColor:DWORD, dInner:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  .if [xsi].bPadLook != FALSE                           ;Middle of the picture
    invoke GdiFlush
    mov eax, [xsi].Camera.dSizeX
    shr eax, 1
    mov sdX, eax
    mov eax, [xsi].Camera.dSizeY
    shr eax, 1
    mov sdY, eax
    Scaled 10
    mov sdHalf, eax
    sub sdX, eax
    add eax, eax
    mov dWidth, eax
    Box sdX, sdY, dWidth, 2, [xsi].Colors.dCross
    mov eax, sdHalf
    add sdX, eax
    sub sdY, eax
    Box sdX, sdY, 2, dWidth, [xsi].Colors.dCross
  .endif
  mov edi, [xsi].City.dHover
  .if edi == -1 || edi == 0 || edi >= [xsi].City.dBlocks || [xsi].dDrag != 0
    ExitMethod
  .endif
  OCall xsi.BlockText, edi, addr cTitle, addr cDetail, addr cMore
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
  .if [xsi].bPadLook != FALSE
    mov eax, sdX
    mov ecx, sdY
    add ecx, sdHalf
  .endif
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
  imul eax, edi, sizeof CITYBLOCK
  add xax, [xsi].City.pBlocks
  mov dColor, 008C8078h                                 ;Small files together
  .if [xax].CITYBLOCK.dKind != KIND_REST
    OCall [xsi].City::DiskCity.NodeColor, [xax].CITYBLOCK.dNode
    mov dColor, $32($invoke(PackColor, xax))
  .endif
  mov eax, dHigh
  sub eax, 2
  mov dInner, eax
  mov eax, sdX
  inc eax
  mov Rct.left, eax
  mov eax, sdY
  inc eax
  mov Rct.top, eax
  Box Rct.left, Rct.top, $Px(4), dInner, dColor              ;The color of the building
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
  local Rct:RECT, pColors:POINTER, pNames:POINTER, dCount:DWORD, dHigh:DWORD, dSquare:DWORD, dColor:DWORD
  local pName:POINTER, sdY:SDWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  c2m pColors, offset TypeColors, xax
  c2m pNames, offset TypeNames, xax
  mov dCount, TYPE_COUNT + 1                            ;And the folders
  .if [xsi].bContrast != FALSE
    c2m pColors, offset TypeContrast, xax
  .endif
  .if [xsi].City.dColorMode == COLOR_AGE
    c2m pColors, offset AgeColors, xax
    .if [xsi].bContrast != FALSE
      c2m pColors, offset AgeContrast, xax
    .endif
    c2m pNames, offset AgeNames, xax
    mov dCount, 5
  .endif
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
  .while edi < dCount
    imul eax, edi, sizeof CITYCOLOR
    add xax, pColors
    mov dColor, $32($invoke(PackColor, xax))
    OCall xsi.DrawSquare, Rct.left, sdY, dSquare, dColor
    mov eax, dSquare
    add eax, $Px(7)                                          ;Gap between the square and its text
    add Rct.left, eax
    m2m Rct.right, [xsi].Camera.dSizeX, eax
    mov xcx, pNames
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
; Purpose:    Show the list of the largest files or of the results of the search. The line below a name
;             shows the size, compared with the largest file.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawList, uses xbx xdi xsi
  local Rct:RECT, sdLeft:SDWORD, sdTop:SDWORD, dWidth:DWORD, dHigh:DWORD, dLine:DWORD, cSize[32]:CHR, dColor:DWORD, pName:POINTER
  local sdBottom:SDWORD, pTitle:POINTER, sdRight:SDWORD, dListNode:DWORD, dSquare:DWORD, sdY:SDWORD, dPart:DWORD, dShown:DWORD
  local dSizeWidth:DWORD, qLargest:QWORD, pItem:POINTER, dBack:DWORD, dLast:DWORD, dNameWidth:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  Scaled LIST_WIDTH
  mov dWidth, eax
  mov ecx, [xsi].Camera.dSizeX
  mov sdRight, ecx
  sub ecx, eax
  mov sdLeft, ecx
  Scaled UPPER_BAR
  mov sdTop, eax
  Scaled LOWER_BAR
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov sdBottom, ecx
  sub ecx, sdTop
  mov dHigh, ecx
  invoke GdiFlush
  OCall xsi.Shade, sdLeft, sdTop, dWidth, dHigh, [xsi].Colors.dPanel
  Box sdLeft, sdTop, 1, dHigh, [xsi].Colors.dEdge
  Scaled LIST_LINE
  mov dLine, eax
  Scaled 10
  mov dSquare, eax
  Scaled 80
  mov dSizeWidth, eax

  c2m pTitle, $OfsCStr("Largest files"), xax
  .if [xsi].cFind[0] != 0
    c2m pTitle, $OfsCStr("Largest results of the search"), xax
  .endif
  mov eax, sdLeft
  add eax, $Px(14)
  mov Rct.left, eax
  mov eax, sdRight
  sub eax, $Px(14)
  mov Rct.right, eax
  sub eax, Rct.left
  sub eax, dSquare
  sub eax, $Px(8)
  mov dNameWidth, eax
  m2m Rct.top, sdTop, eax
  Scaled LIST_TOP
  mov Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hBigFont
  invoke WriteLine, xbx, pTitle, addr Rct, DT_LEFT or DT_VCENTER, [xsi].Colors.dGold
  invoke SelectObject, xbx, [xsi].hTextFont
  QCopy qLargest, [xsi].Tree.Top_.qSize                 ;The first one is the largest

  mov dShown, 0
  mov edi, [xsi].sdListTop
  .while edi < [xsi].Tree.dTop
    m2m Rct.top, Rct.bottom, eax
    add eax, dLine
    .break .if SDWORD ptr eax > sdBottom
    mov Rct.bottom, eax
    inc dShown
    m2m dColor, [xsi].Colors.dNormal, eax
    mov dBack, -1                                       ;None
    .if edi == [xsi].sdListHover
      m2m dBack, [xsi].Colors.dHover, eax
      .if [xsi].bContrast != FALSE
        m2m dColor, [xsi].Colors.dHoverText, eax
      .endif
    .endif
    .if edi == [xsi].sdListSel
      m2m dBack, [xsi].Colors.dLine, eax
      m2m dColor, [xsi].Colors.dLineText, eax
    .endif
    invoke GdiFlush
    .if dBack != -1
      mov eax, sdLeft
      inc eax
      mov sdY, eax
      Box sdY, Rct.top, dWidth, dLine, dBack
    .endif
    imul eax, edi, sizeof DISKTOP
    lea xcx, [xsi].Tree.Top_
    add xcx, xax
    mov pItem, xcx
    m2m dListNode, [xcx].DISKTOP.dNode, eax
    ;Color and size
    OCall [xsi].City::DiskCity.NodeColor, dListNode
    mov dPart, $32($invoke(PackColor, xax))
    mov eax, dLine
    sub eax, dSquare
    shr eax, 1
    add eax, Rct.top
    mov sdY, eax
    OCall xsi.DrawSquare, Rct.left, sdY, dSquare, dPart
    mov eax, dSquare
    add eax, $Px(8)                                          ;Gap between the square and the name
    add Rct.left, eax
    mov xcx, pItem
    fild [xcx].DISKTOP.qSize
    fimul dNameWidth
    fild qLargest
    fdivp st(1), st(0)
    fistp dPart
    mov eax, Rct.bottom
    sub eax, 2
    mov sdY, eax
    Box Rct.left, sdY, dNameWidth, 1, [xsi].Colors.dRule
    Box Rct.left, sdY, dPart, 1, [xsi].Colors.dFocus
    mov xcx, pItem
    lea xcx, [xcx].DISKTOP.qSize
    invoke FormatSize, xcx, addr cSize
    OCall [xsi].Tree::DiskTree.GetNodeName, dListNode
    mov pName, xax
    invoke WriteLine, xbx, addr cSize, addr Rct, DT_RIGHT or DT_VCENTER, dColor
    mov eax, dSizeWidth
    sub Rct.right, eax
    invoke WriteLine, xbx, pName, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, dColor
    mov eax, dSizeWidth
    add Rct.right, eax
    mov eax, dSquare
    add eax, $Px(8)                                          ;Back to the square
    sub Rct.left, eax
    inc edi
  .endw

  ;Which part of the list is visible?
  mov eax, dShown
  .if eax != 0 && eax < [xsi].Tree.dTop
    invoke GdiFlush
    Scaled LIST_TOP
    mov ecx, sdBottom
    sub ecx, eax
    mov dHigh, ecx
    mov sdTop, eax
    mov eax, dHigh
    mul dShown
    div [xsi].Tree.dTop
    mov dPart, eax                                      ;Length of the visible part
    mov eax, dHigh
    mul [xsi].sdListTop
    div [xsi].Tree.dTop
    add eax, sdTop
    mov sdY, eax
    mov eax, sdRight
    sub eax, $Px(5)
    mov Rct.left, eax
    Box Rct.left, sdY, $Px(3), dPart, [xsi].Colors.dSlider
  .endif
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
; Purpose:    Draw a button or a folder of the upper bar and remember its place for the mouse.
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
  .if eax == [xsi].dPartHover && [xsi].bPadLook == FALSE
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
  OCall [xsi].City::DiskCity.Draw, addr [xsi].Camera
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
; Purpose:    Write the names of the districts and of the large buildings, the largest first. A sign
;             that would cover another one is left out.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawSigns, uses xbx xdi xsi
  local Signs[SIGN_COUNT]:DISKSIGN, dCandidates:DWORD, dUsed:DWORD, dIndex:DWORD, r4Focal:REAL4, r4Weight:REAL4
  local Point:D3Vector, Diff:D3Vector, r4Depth_:REAL4, r4Limit:REAL4, sdX:SDWORD, sdY:SDWORD, r4Side:REAL4, dEdge:DWORD, dCount:DWORD
  local cText[40]:CHR, Rct:RECT, RctCut:RECT, szExtent:POINT, sdBest:SDWORD, dColor:DWORD, r4MiddleX:REAL4, r4MiddleZ:REAL4, dChars:DWORD
  local sdBestX:SDWORD, sdUpper:SDWORD, sdLower:SDWORD, dKind:DWORD, dBack:DWORD, sdRight:SDWORD, r4BestWay:REAL4, dSignEdge:DWORD

  SetObject xsi
  mov dCandidates, 0
  mov dUsed, 0
  mov [xsi].dSigns, 0
  mov eax, [xsi].Camera.dSizeY
  shr eax, 1
  cvtsi2ss xmm0, eax
  divss xmm0, [xsi].Camera.r4ViewTan
  movss r4Focal, xmm0
  Scaled UPPER_BAR
  mov sdUpper, eax
  Scaled 32
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov sdLower, ecx
  m2m sdRight, [xsi].Camera.dSizeX, eax
  .if [xsi].bShowList != FALSE
    Scaled LIST_WIDTH
    sub sdRight, eax
  .endif

  mov dIndex, 1
  mov xbx, [xsi].City.pBlocks
  add xbx, sizeof CITYBLOCK
  .while TRUE
    mov eax, dIndex
    .break .if eax >= [xsi].City.dBlocks
    .if [xbx].CITYBLOCK.dKind == KIND_REST || [xbx].CITYBLOCK.bLit == FALSE
      jmp @@Next
    .endif
    movss xmm0, [xbx].CITYBLOCK.Now_.r4X0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4X1
    mulss xmm0, r4MtHalf
    movss r4MiddleX, xmm0
    movss Point.r4X, xmm0
    m2m Point.r4Y, [xbx].CITYBLOCK.Now_.r4Y1, eax
    movss xmm0, [xbx].CITYBLOCK.Now_.r4Z0
    addss xmm0, [xbx].CITYBLOCK.Now_.r4Z1
    mulss xmm0, r4MtHalf
    movss r4MiddleZ, xmm0
    movss Point.r4Z, xmm0
    ;Size in the picture
    movss xmm0, [xbx].CITYBLOCK.Now_.r4X1
    subss xmm0, [xbx].CITYBLOCK.Now_.r4X0
    movss xmm1, [xbx].CITYBLOCK.Now_.r4Z1
    subss xmm1, [xbx].CITYBLOCK.Now_.r4Z0
    mulss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss r4Side, xmm0
    VSub Diff, Point, [xsi].Camera.Displacement
    VDot Diff, [xsi].Camera.VectronZ.Vt
    comiss xmm0, r4MtTwo
    jbe @@Next
    movss r4Depth_, xmm0
    movss xmm1, r4Side
    mulss xmm1, r4Focal
    divss xmm1, xmm0
    movss r4Weight, xmm1
    Scaled 64                                           ;A district needs this width in the picture for a sign
    .if [xbx].CITYBLOCK.dKind == KIND_FILE
      Scaled 80                                         ;A building must be nearer
    .endif
    cvtsi2ss xmm0, eax
    comiss xmm1, xmm0
    jbe @@Next
    .if [xbx].CITYBLOCK.dKind == KIND_FILE              ;Folders first
      mulss xmm1, $CReal4(0.3)
      movss r4Weight, xmm1
    .endif

    ;District: middle of the edge that is the lowest one in the picture. Building: middle of the roof
    mov sdBest, 80000000h                               ;Smallest SDWORD
    mov dEdge, 0
    .while dEdge < 4
      .if [xbx].CITYBLOCK.dKind == KIND_DISTRICT
        m2m Point.r4X, r4MiddleX, eax
        m2m Point.r4Z, r4MiddleZ, eax
        .if dEdge == 0
          m2m Point.r4X, [xbx].CITYBLOCK.Now_.r4X0, eax
        .elseif dEdge == 1
          m2m Point.r4X, [xbx].CITYBLOCK.Now_.r4X1, eax
        .elseif dEdge == 2
          m2m Point.r4Z, [xbx].CITYBLOCK.Now_.r4Z0, eax
        .else
          m2m Point.r4Z, [xbx].CITYBLOCK.Now_.r4Z1, eax
        .endif
      .endif
      VSub Diff, Point, [xsi].Camera.Displacement
      VDot Diff, [xsi].Camera.VectronZ.Vt
      comiss xmm0, r4MtTwo
      .if !CARRY?
        movss xmm3, r4Focal
        divss xmm3, xmm0
        VDot Diff, [xsi].Camera.VectronX.Vt
        mulss xmm0, xmm3
        cvtss2si eax, xmm0
        mov ecx, [xsi].Camera.dSizeX
        shr ecx, 1
        add eax, ecx
        mov sdX, eax
        VDot Diff, [xsi].Camera.VectronY.Vt
        mulss xmm0, xmm3
        cvtss2si ecx, xmm0
        mov eax, [xsi].Camera.dSizeY
        shr eax, 1
        sub eax, ecx
        .if SDWORD ptr eax > sdBest
          mov sdBest, eax
          m2m sdBestX, sdX, ecx
          VDot Diff, Diff
          sqrtss xmm0, xmm0
          movss r4BestWay, xmm0
        .endif
      .endif
      .break .if [xbx].CITYBLOCK.dKind != KIND_DISTRICT
      inc dEdge
    .endw
    mov eax, sdBest
    .if SDWORD ptr eax < sdUpper || SDWORD ptr eax > sdLower
      jmp @@Next
    .endif
    mov eax, sdBestX
    .if SDWORD ptr eax < 0 || SDWORD ptr eax > sdRight
      jmp @@Next
    .endif

    ;Insert it, the largest first
    mov ecx, dCandidates
    mov eax, r4Weight                                   ;Positive: compare like integers
    .if ecx == SIGN_COUNT
      dec ecx
      imul edx, ecx, sizeof DISKSIGN
      .if eax <= Signs[xdx].r4Weight
        jmp @@Next
      .endif
    .else
      inc dCandidates
    .endif
    imul edx, ecx, sizeof DISKSIGN
    lea xdi, Signs
    add xdi, xdx
    .while ecx != 0
      .break .if eax <= [xdi - sizeof DISKSIGN].DISKSIGN.r4Weight
      s2s DISKSIGN ptr [xdi], DISKSIGN ptr [xdi - sizeof DISKSIGN], xmm0, xmm1, xdx, xdx
      sub xdi, sizeof DISKSIGN
      dec ecx
    .endw
    mov [xdi].DISKSIGN.r4Weight, eax
    m2m [xdi].DISKSIGN.dBlock, dIndex, eax
    m2m [xdi].DISKSIGN.sdX, sdBestX, eax
    m2m [xdi].DISKSIGN.sdY, sdBest, eax
    m2m [xdi].DISKSIGN.r4Way, r4BestWay, eax
  @@Next:
    add xbx, sizeof CITYBLOCK
    inc dIndex
  .endw

  ;Write them
  invoke SelectObject, [xsi].Camera.hDC, [xsi].hTextFont
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax >= dCandidates
    imul eax, eax, sizeof DISKSIGN
    lea xdi, Signs
    add xdi, xax
    imul eax, [xdi].DISKSIGN.dBlock, sizeof CITYBLOCK
    mov xbx, [xsi].City.pBlocks
    add xbx, xax
    m2m dKind, [xbx].CITYBLOCK.dKind, eax
    OCall [xsi].Tree::DiskTree.GetNodeName, [xbx].CITYBLOCK.dNode
    ;Not more than 28 characters
    xor ecx, ecx
    .while ecx < 28
      mov dx, CHR ptr [xax + sizeof(CHR)*xcx]
      mov cText[sizeof(CHR)*xcx], dx
      .break .if dx == 0
      inc ecx
    .endw
    .if ecx == 28
      mov cText[sizeof(CHR)*27], 2026h                  ;Three points in one character
      mov cText[sizeof(CHR)*28], 0
    .endif
    mov dChars, ecx
    invoke GetTextExtentPoint32, [xsi].Camera.hDC, addr cText, dChars, addr szExtent
    mov eax, szExtent.x
    add eax, $Px(16)                                         ;8 on each side
    shr eax, 1
    mov ecx, [xdi].DISKSIGN.sdX
    sub ecx, eax
    mov Rct.left, ecx
    add ecx, szExtent.x
    add ecx, $Px(16)
    mov Rct.right, ecx
    mov eax, [xdi].DISKSIGN.sdY
    sub eax, szExtent.y
    sub eax, $Px(5)
    .if dKind == KIND_FILE
      sub eax, $Px(9)                                        ;The sign of a building stands on a post
    .endif
    mov Rct.top, eax
    add eax, szExtent.y
    add eax, $Px(5)
    mov Rct.bottom, eax

    ;Free place?
    mov dCount, 0
    lea xbx, [xsi].SignRects
    .while TRUE
      mov eax, dCount
      .break .if eax >= dUsed
      invoke IntersectRect, addr RctCut, addr Rct, xbx
      .break .if eax != 0
      add xbx, sizeof RECT
      inc dCount
    .endw
    ;Behind another building?
    mov eax, dCount
    .if eax == dUsed
      OCall [xsi].City::DiskCity.Pick, addr [xsi].Camera, [xdi].DISKSIGN.sdX, [xdi].DISKSIGN.sdY
      movss xmm0, [xsi].City.r4HitWay
      mulss xmm0, $CReal4(1.02)
      addss xmm0, r4MtOne
      comiss xmm0, [xdi].DISKSIGN.r4Way
      .if CARRY? && eax != -1
        mov dCount, -1
      .endif
    .endif
    mov eax, dCount
    .if eax == dUsed
      s2s RECT ptr [xbx], Rct, xmm0, xmm1, xax, xcx
      invoke InflateRect, xbx, 3, 2
      mov eax, dUsed
      m2m [xsi + sizeof(DWORD)*xax].$Obj(Application).SignBlocks, [xdi].DISKSIGN.dBlock, ecx
      inc dUsed
      m2m [xsi].dSigns, dUsed, eax
      m2m dBack, [xsi].Colors.dFolderSign, eax ;Blue sign for folders
      m2m dSignEdge, [xsi].Colors.dFolderEdge, eax
      m2m dColor, [xsi].Colors.dBright, eax
      .if dKind == KIND_FILE
        m2m dBack, [xsi].Colors.dFileSign, eax ;Dark sign for files
        m2m dSignEdge, [xsi].Colors.dFileEdge, eax
        m2m dColor, [xsi].Colors.dNormal, eax
      .endif
      mov eax, [xdi].DISKSIGN.dBlock
      .if eax == [xsi].City.dHover
        m2m dBack, [xsi].Colors.dLine, eax
        .if [xsi].bContrast != FALSE
          m2m dColor, [xsi].Colors.dLineText, eax
        .endif
        m2m dSignEdge, [xsi].Colors.dSignMark, eax ;Yellow border below the pointer
      .endif
      mov eax, Rct.right
      sub eax, Rct.left
      mov sdX, eax
      mov eax, Rct.bottom
      sub eax, Rct.top
      mov sdY, eax
      .if dKind == KIND_FILE
        Box [xdi].DISKSIGN.sdX, Rct.bottom, 1, $Px(9), dSignEdge ;Post
      .endif
      Box Rct.left, Rct.top, sdX, sdY, dSignEdge
      add Rct.left, 1
      add Rct.top, 1
      sub sdX, 2
      sub sdY, 2
      Box Rct.left, Rct.top, sdX, sdY, dBack
      sub Rct.left, 1
      sub Rct.top, 1
      invoke WriteLine, [xsi].Camera.hDC, addr cText, addr Rct, DT_CENTER or DT_VCENTER, dColor
      invoke GdiFlush
    .endif
    inc dIndex
  .endw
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
; Purpose:    Show the list of the drives.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawStart, uses xbx xdi xsi
  local Rct:RECT, cText[128]:CHR, cUsed[32]:CHR, cTotal[32]:CHR, dIndex:DWORD, sdLeft:SDWORD, dWidth:DWORD, dHigh:DWORD, dLine:DWORD
  local qUsed:QWORD, dPart:DWORD, dBar:DWORD, sdY:SDWORD, dColor:DWORD, dEdge:DWORD, bRoom:DWORD, sdBottom:SDWORD, dBarColor:DWORD
  local dPercent:DWORD, dSoftText:DWORD, dGoldText:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  FullRect 40
  invoke SelectObject, xbx, [xsi].hHugeFont
  invoke WriteShadowText, xbx, $OfsCStr("DiskView3D"), addr Rct, DT_CENTER or DT_TOP, [xsi].Colors.dTitle
  FullRect 126
  invoke SelectObject, xbx, [xsi].hBigFont
  invoke WriteShadowText, xbx, $OfsCStr("Which drive should be shown as a city?"), addr Rct, DT_CENTER or DT_TOP, [xsi].Colors.dPlain

  Scaled 640
  mov dWidth, eax
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, eax
  sar ecx, 1
  mov sdLeft, ecx
  OCall xsi.StartRow                                    ;eax = height of a line
  mov dLine, eax
  sub eax, $Px(6)
  mov dHigh, eax
  Scaled 44                                             ;Many drives: no place for the bar
  mov bRoom, FALSE
  .if eax <= dHigh
    mov bRoom, TRUE
  .endif
  Scaled DRIVE_TOP
  mov Rct.top, eax
  mov dIndex, 0
  .while TRUE
    mov eax, dIndex
    .break .if eax > [xsi].dDrives
    m2m dEdge, [xsi].Colors.dEdge, eax
    m2m dColor, [xsi].Colors.dNormal, eax
    m2m dSoftText, [xsi].Colors.dSoft, eax
    m2m dGoldText, [xsi].Colors.dGold, eax
    invoke GdiFlush
    mov eax, dIndex
    .if eax == [xsi].dRow
      m2m dEdge, [xsi].Colors.dFocus, eax ;Blue border: chosen
      m2m dColor, [xsi].Colors.dHoverText, eax
      .if [xsi].bContrast != FALSE
        mov dSoftText, eax
        mov dGoldText, eax
      .endif
    .endif
    OCall xsi.DrawPanel, sdLeft, Rct.top, dWidth, dHigh, dEdge
    mov eax, dIndex
    .if eax == [xsi].dRow
      mov eax, sdLeft
      inc eax
      mov sdY, eax
      mov eax, Rct.top
      inc eax
      mov Rct.left, eax
      mov eax, dWidth
      sub eax, 2
      mov dPart, eax
      mov eax, dHigh
      sub eax, 2
      mov dBar, eax
      Box sdY, Rct.left, dPart, dBar, [xsi].Colors.dHover
    .endif
    mov eax, Rct.top
    add eax, dHigh
    mov Rct.bottom, eax
    mov sdBottom, eax
    mov eax, sdLeft
    add eax, dWidth
    sub eax, $Px(18)
    mov Rct.right, eax
    Scaled 20
    add eax, sdLeft
    mov Rct.left, eax
    mov eax, dIndex
    .if eax == [xsi].dDrives
      invoke SelectObject, xbx, [xsi].hTextFont
      invoke WriteLine, xbx, $OfsCStr("Choose a folder ..."), addr Rct, DT_LEFT or DT_VCENTER, dColor
      invoke WriteLine, xbx, $OfsCStr("Ctrl+O, or drop a folder on this window"), addr Rct, DT_RIGHT or DT_VCENTER, dSoftText
    .else
      imul eax, eax, sizeof DRIVEINFO
      lea xdi, [xsi].Drives
      add xdi, xax
      .if bRoom != FALSE
        invoke SelectObject, xbx, [xsi].hBigFont
      .else
        invoke SelectObject, xbx, [xsi].hTextFont
      .endif
      invoke wsprintf, addr cText, $OfsCStr("%.2s"), xdi
      invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER, dGoldText
      invoke SelectObject, xbx, [xsi].hTextFont
      Scaled 50
      add Rct.left, eax
      .if bRoom != FALSE && [xdi].DRIVEINFO.bKnown != FALSE
        Scaled 14                                       ;The bar is below the text
        sub Rct.bottom, eax
      .endif
      invoke WriteLine, xbx, addr [xdi].DRIVEINFO.cLabel, addr Rct, DT_LEFT or DT_VCENTER, dColor
      .if [xdi].DRIVEINFO.bKnown != FALSE
        QCopy qUsed, [xdi].DRIVEINFO.qTotal
        mov eax, DWORD ptr [xdi].DRIVEINFO.qFree[0]
        mov edx, DWORD ptr [xdi].DRIVEINFO.qFree[4]
        sub DWORD ptr qUsed[0], eax
        sbb DWORD ptr qUsed[4], edx
        invoke FormatSize, addr qUsed, addr cUsed
        invoke FormatSize, addr [xdi].DRIVEINFO.qTotal, addr cTotal
        fild qUsed
        fmul $CReal4(100.0)
        fild [xdi].DRIVEINFO.qTotal
        fdivp st(1), st(0)
        fistp dPercent
        invoke wsprintf, addr cText, $OfsCStr("%s of %s used, %u %%"), addr cUsed, addr cTotal, dPercent
        invoke WriteLine, xbx, addr cText, addr Rct, DT_RIGHT or DT_VCENTER, dSoftText
        .if bRoom != FALSE
          mov eax, Rct.right
          sub eax, Rct.left
          mov dBar, eax
          Scaled 5
          mov dPart, eax
          Scaled 17
          mov ecx, sdBottom
          sub ecx, eax
          mov sdY, ecx
          invoke GdiFlush
          .if [xsi].bContrast != FALSE                  ;Frame around the bar
            Box Rct.left, sdY, dBar, dPart, [xsi].Colors.dEdge
            inc Rct.left
            inc sdY
            sub dBar, 2
            sub dPart, 2
          .endif
          Box Rct.left, sdY, dBar, dPart, [xsi].Colors.dGauge
          fild qUsed
          fild [xdi].DRIVEINFO.qTotal
          fdivp st(1), st(0)
          fimul dBar
          fistp dBar
          m2m dBarColor, [xsi].Colors.dFocus, eax
          .if dPercent >= 90                            ;Almost full: orange
            m2m dBarColor, [xsi].Colors.dGaugeFull, eax
          .endif
          Box Rct.left, sdY, dBar, dPart, dBarColor
        .endif
      .endif
    .endif
    mov eax, dLine
    add Rct.top, eax
    inc dIndex
  .endw
  FullRect 0
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke WriteShadowText, xbx, $OfsCStr("The files are only shown. Nothing is deleted, moved or changed."), addr Rct, DT_CENTER or DT_BOTTOM, [xsi].Colors.dPlain
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawUpperBar
; Purpose:    Show the path, the size and the buttons. Each folder of the path can be clicked.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawUpperBar, uses xbx xdi xsi
  local cText[256]:CHR, cSize[32]:CHR, cCount[32]:CHR, Rct:RECT, Chain[CRUMB_COUNT]:DWORD, dHigh:DWORD, dWidth:DWORD, dTotal:DWORD
  local dIndex:DWORD, dNode:DWORD, dAction:DWORD, bOn:DWORD, pText:POINTER, sdRight:SDWORD, bCut:DWORD, dGap:DWORD, dColor:DWORD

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
    .elseif eax == IDM_FIND
      .if [xsi].bFind != FALSE || [xsi].cFind[0] != 0
        mov bOn, TRUE
      .endif
    .elseif eax == IDM_KEYS
      m2m bOn, [xsi].bShowHelp, ecx
    .elseif eax == IDM_AGE && [xsi].City.dColorMode == COLOR_AGE
      mov dAction, IDM_TYPE                             ;The button changes to the other one
      c2m pText, offset szColorAge, xax
    .endif
    mov dWidth, $32($invoke(TextWidth, xbx, pText))
    Scaled 20                                           ;10 on each side of the text
    add dWidth, eax
    mov eax, Rct.right
    sub eax, dWidth
    mov ecx, [xsi].Camera.dSizeX
    shr ecx, 2
    .break .if SDWORD ptr eax < ecx                     ;Narrow window: the path needs a place
    mov Rct.left, eax
    OCall xsi.DrawPart, pText, addr Rct, dAction, bOn, [xsi].Colors.dNormal
    mov eax, Rct.left
    sub eax, $Px(4)                                          ;Gap between the buttons
    mov Rct.right, eax
  .endw
  mov eax, Rct.right
  sub eax, $Px(MARGIN)
  mov sdRight, eax

  ;How many folders of the path have a place? The last ones are the most important
  invoke SelectObject, xbx, [xsi].hBigFont
  Scaled 16
  mov dGap, eax                                         ;Place of the small arrow
  xor edi, edi
  mov dTotal, 0
  mov bCut, FALSE
  m2m dNode, [xsi].City.dRoot, eax
  .while TRUE
    OCall [xsi].Tree::DiskTree.GetNodeName, dNode
    invoke TextWidth, xbx, xax
    add eax, $Px(12)                                         ;6 on each side
    add eax, dGap
    add dTotal, eax
    mov eax, dGap
    shl eax, 2                                          ;Place for the three points
    add eax, dTotal
    add eax, $Px(MARGIN)
    .if edi == CRUMB_COUNT || (edi != 0 && SDWORD ptr eax > sdRight)
      mov bCut, TRUE
      .break
    .endif
    mov eax, dNode
    mov Chain[sizeof(DWORD)*xdi], eax
    inc edi
    .break .if eax == 0
    OCall [xsi].Tree::DiskTree.GetNode, dNode
    m2m dNode, [xax].DISKNODE.dParent, ecx
  .endw
  m2m Rct.left, $Px(MARGIN - 6), eax
  Scaled 4
  mov Rct.top, eax
  Scaled 34
  mov Rct.bottom, eax
  .if bCut != FALSE
    invoke TextWidth, xbx, offset szPoints
    add eax, $Px(12)
    add eax, Rct.left
    mov Rct.right, eax
    or dNode, PART_NODE
    OCall xsi.DrawPart, offset szPoints, addr Rct, dNode, FALSE, [xsi].Colors.dSoft
  .endif
  .while edi != 0
    .if bCut != FALSE                                   ;Not the first one
      m2m Rct.left, Rct.right, eax
      add eax, dGap
      mov Rct.right, eax
      invoke WriteLine, xbx, offset szArrow, addr Rct, DT_CENTER or DT_VCENTER, [xsi].Colors.dSoft
      m2m Rct.left, Rct.right, eax
    .endif
    mov bCut, TRUE
    dec edi
    m2m dNode, Chain[sizeof(DWORD)*xdi], eax
    OCall [xsi].Tree::DiskTree.GetNodeName, dNode
    mov pText, xax
    invoke TextWidth, xbx, pText
    add eax, $Px(12)
    add eax, Rct.left
    .if SDWORD ptr eax > sdRight
      mov eax, sdRight
    .endif
    mov Rct.right, eax
    m2m dColor, [xsi].Colors.dSoft, eax
    .if edi == 0
      m2m dColor, [xsi].Colors.dGold, eax                             ;The folder that is shown
    .endif
    or dNode, PART_NODE
    OCall xsi.DrawPart, pText, addr Rct, dNode, FALSE, dColor
  .endw

  ;Size
  OCall [xsi].Tree::DiskTree.GetNode, [xsi].City.dRoot
  mov xdi, xax
  OCall [xsi].Tree::DiskTree.Enter                      ;Size and number belong together
  invoke FormatSize, addr [xdi].DISKNODE.qSize, addr cSize
  invoke FormatCount, [xdi].DISKNODE.dFiles, addr cCount
  OCall [xsi].Tree::DiskTree.Leave_
  invoke wsprintf, addr cText, $OfsCStr("%s in %s files"), addr cSize, addr cCount
  .if [xsi].Tree.bReading != FALSE
    invoke StrCat, addr cText, $OfsCStr("    reading ...")
  .elseif [xsi].Updates.bManual != FALSE
    invoke StrCat, addr cText, $OfsCStr("    reading again ...")
  .elseif [xsi].Tree.bFull != FALSE
    invoke StrCat, addr cText, $OfsCStr("    not complete: too many files for this program")
  .endif
  .if [xsi].Tree.dLocked != 0
    invoke FormatCount, [xsi].Tree.dLocked, addr cCount
    invoke StrCat, addr cText, $OfsCStr("    locked folders: ")
    invoke StrCat, addr cText, addr cCount
  .endif
  m2m Rct.left, $Px(MARGIN), eax
  m2m Rct.right, sdRight, eax
  Scaled 35
  mov Rct.top, eax
  Scaled 58
  mov Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke WriteLine, xbx, addr cText, addr Rct, DT_LEFT or DT_VCENTER or DT_END_ELLIPSIS, [xsi].Colors.dSoft
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FlyTo
; Purpose:    Mark a file or folder and fly there.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method Application.FlyTo, uses xbx xsi, dNode:DWORD
  SetObject xsi
  m2m [xsi].City.dMarked, dNode, eax
  m2m [xsi].r4Mark, $CReal4(8.0), eax                   ;The arrow is shown so long [s]
  OCall [xsi].City::DiskCity.FindPlace, dNode
  imul eax, eax, sizeof CITYBLOCK
  mov xbx, [xsi].City.pBlocks
  add xbx, xax
  movss xmm0, [xbx].CITYBLOCK.Goal.r4X0
  addss xmm0, [xbx].CITYBLOCK.Goal.r4X1
  mulss xmm0, r4MtHalf
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, [xbx].CITYBLOCK.Goal.r4Z0
  addss xmm0, [xbx].CITYBLOCK.Goal.r4Z1
  mulss xmm0, r4MtHalf
  movss [xsi].GoalFocus.r4Z, xmm0
  movss xmm0, [xbx].CITYBLOCK.Goal.r4Y1
  mulss xmm0, $CReal4(0.7)                              ;Look at the upper part
  movss [xsi].GoalFocus.r4Y, xmm0
  movss xmm0, [xbx].CITYBLOCK.Goal.r4X1
  subss xmm0, [xbx].CITYBLOCK.Goal.r4X0
  movss xmm1, [xbx].CITYBLOCK.Goal.r4Z1
  subss xmm1, [xbx].CITYBLOCK.Goal.r4Z0
  maxss xmm0, xmm1
  movss xmm1, [xbx].CITYBLOCK.Goal.r4Y1
  subss xmm1, [xbx].CITYBLOCK.Goal.r4Y0
  maxss xmm0, xmm1
  mulss xmm0, $CReal4(2.4)                              ;Distance: the building fills less than half of the picture
  addss xmm0, $CReal4(30.0)                             ;[m]
  movss [xsi].r4GoalDist, xmm0
  m2m [xsi].r4GoalPitch, $CReal4(0.95), eax         ;Steep: other buildings do not hide it
  m2m [xsi].r4Follow, $CReal4(4.0), eax                 ;Slow start for a long way
  mov [xsi].bMoving, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Go
; Purpose:    Show another folder of the tree.
; Arguments:  Arg1: Number of the node.
; Return:     Nothing.

Method Application.Go, uses xbx xsi, dNode:DWORD
  SetObject xsi
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  mov ecx, [xax].DISKNODE.dFlags
  .if ecx & NODE_LINK
    OCall xsi.Say, $OfsCStr("This is only a link to another place")
    ExitMethod
  .elseif ecx & NODE_LOCKED
    OCall xsi.Say, $OfsCStr("Windows does not allow reading this folder")
    ExitMethod
  .elseif !(ecx & NODE_FOLDER)
    ExitMethod
  .endif
  mov edx, [xax].DISKNODE.dChildren
  .if edx == 0 && ecx & NODE_READ
    OCall xsi.Say, $OfsCStr("This folder is empty")
    ExitMethod
  .endif
  m2z [xsi].r4Message
  mov [xsi].dClicked, -1
  OCall [xsi].Tree::DiskTree.Find, dNode, addr [xsi].cFind
  mov [xsi].dSigns, 0                                   ;They belong to the old buildings
  OCall [xsi].City::DiskCity.Build, dNode, TRUE
  mov [xsi].sdListTop, 0
  mov [xsi].sdListSel, -1
  .if [xsi].City.bMoved != FALSE                        ;The city has new coordinates, the view goes on
    for Axis, <X, Y, Z>
      movss xmm0, [xsi].Focus.r4&Axis
      mulss xmm0, [xsi].City.r4MoveScale
      addss xmm0, [xsi].City.r4Move&Axis
      movss [xsi].Focus.r4&Axis, xmm0
    endm
    movss xmm0, [xsi].r4Dist
    mulss xmm0, [xsi].City.r4MoveScale
    movss [xsi].r4Dist, xmm0
  .endif
  OCall xsi.Overview, FALSE
  OCall xsi.UpdateHover
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GoTop
; Purpose:    Show the first level: the folder or drive that was read.
; Arguments:  None.
; Return:     Nothing.

Method Application.GoTop, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].City.dRoot
  .if ebx == 0                                          ;Already there: see everything
    OCall xsi.Overview, FALSE
  .else
    .while TRUE                                         ;In which district of the first level was I?
      OCall [xsi].Tree::DiskTree.GetNode, ebx
      mov eax, [xax].DISKNODE.dParent
      .break .if eax == 0
      mov ebx, eax
    .endw
    mov [xsi].City.dMarked, ebx
    m2m [xsi].r4Mark, $CReal4(4.0), ecx                 ;[s]
    OCall xsi.Go, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.GoUp
; Purpose:    Show the folder above, or the list of the drives.
; Arguments:  None.
; Return:     Nothing.

Method Application.GoUp, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].City.dRoot
  .if ebx == 0
    OCall xsi.ShowStart
  .else
    OCall [xsi].Tree::DiskTree.GetNode, ebx
    m2m [xsi].City.dMarked, ebx, ecx                    ;Where was I?
    m2m [xsi].r4Mark, $CReal4(4.0), ecx                 ;[s]
    OCall xsi.Go, [xax].DISKNODE.dParent
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi
  local dWndPosX:DWORD, dWndPosY:DWORD, dWndWidth:DWORD, dWndHeight:DWORD
  local Rct:RECT, hBmp:HBITMAP, dArgs:DWORD, pArgs:POINTER

  SetObject xsi
  invoke OleInitialize, NULL                            ;For the dialog to choose a folder
  invoke SetErrorMode, SEM_FAILCRITICALERRORS           ;No message for a drive without a disk
  ACall xsi.Init
  OCall [xsi].Scene::D3Scene.Init, xsi
  OCall [xsi].Camera::D3RasterCamera.Init, xsi
  m2z [xsi].Camera.r4HeadB                              ;No light at the camera
  m2z [xsi].Camera.r4HeadG
  m2z [xsi].Camera.r4HeadR
  m2z [xsi].Camera.r4Layer2
  mov [xsi].Camera.dHazeColor, 005C70A4h                ;Horizon, see DiskCity.DrawSky
  m2m [xsi].Camera.r4ViewTan, r4ViewTangent, eax
  OCall [xsi].Tree::DiskTree.Init, xsi
  OCall [xsi].Updates::DiskUpdate.Init, xsi, addr [xsi].Tree
  OCall [xsi].City::DiskCity.Init, xsi, addr [xsi].Tree

  ;Textures
  xor ebx, ebx
  .while ebx < TEX_COUNT
    lea xax, TextureNames
    mov xdi, [xax + sizeof(POINTER)*xbx]
    invoke LoadPngFromResource, xdi
    .if xax != 0
      mov hBmp, xax
      invoke D3CreateTexture, hBmp
      mov [xsi + sizeof(POINTER)*xbx].$Obj(Application).City.pTextures, xax
      invoke DeleteObject, hBmp
    .endif
    .break .if [xsi + sizeof(POINTER)*xbx].$Obj(Application).City.pTextures == NULL
    inc ebx
  .endw
  .if ebx != TEX_COUNT || [xsi].Tree.pNodes == NULL || [xsi].City.pBlocks == NULL
    invoke MessageBox, 0, $OfsCStr("There is not enough memory."), offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod                                          ;No window: Run returns immediately
  .endif
  OCall [xsi].Pad::XInputPad.Init, xsi, -1              ;The first controller. Works without one too
  mov [xsi].bReady, TRUE
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter
  OCall xsi.ReadDrives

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
                         offset szDiskApp, offset szAppTitle, APPSTYLE, \
                         dWndPosX, dWndPosY, dWndWidth, dWndHeight, NULL, NULL, hInstance, pSelf
  OCall [xsi].Menus::DiskMenu.Setup, xsi, [xsi].hWnd
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT ;Now the DPI is known
  invoke DragAcceptFiles, [xsi].hWnd, TRUE
  OCall xsi.ShowChecks
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd

  ;Folder of the command line
  mov xbx, $invoke(GetCommandLineW)
  invoke CommandLineToArgvW, xbx, addr dArgs
  .if xax != NULL
    mov pArgs, xax
    .if dArgs > 1
      OCall xsi.OpenFolder, POINTER ptr [xax + sizeof POINTER]
    .endif
    invoke LocalFree, pArgs
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListAt
; Purpose:    Find the line of the list below a point.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = line, -1 = list without a line, -2 = not in the list.

Method Application.ListAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].bShowList == FALSE || [xsi].dScreen != SCREEN_CITY
    mov eax, -2
    ExitMethod
  .endif
  Scaled UPPER_BAR
  .if SDWORD ptr eax > sdY
    mov eax, -2
    ExitMethod
  .endif
  Scaled LIST_WIDTH
  mov ecx, [xsi].Camera.dSizeX
  sub ecx, eax
  .if SDWORD ptr ecx > sdX
    mov eax, -2
    ExitMethod
  .endif
  Scaled LIST_TOP
  mov ecx, sdY
  sub ecx, eax
  .if SIGN?
    mov eax, -1
    ExitMethod
  .endif
  mov ebx, ecx
  Scaled LIST_LINE
  mov ecx, eax
  mov eax, ebx
  xor edx, edx
  div ecx
  add eax, [xsi].sdListTop
  .if eax >= [xsi].Tree.dTop
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListStep
; Purpose:    Go to the next or previous line of the list and fly there.
; Arguments:  Arg1: 1 or -1.
; Return:     Nothing.

Method Application.ListStep, uses xbx xsi, sdStep:SDWORD
  SetObject xsi
  mov eax, [xsi].Tree.dTop
  .if eax != 0
    mov ebx, [xsi].sdListSel
    add ebx, sdStep
    .if SDWORD ptr ebx < 0
      lea ebx, [xax - 1]
    .elseif ebx >= eax
      xor ebx, ebx
    .endif
    mov [xsi].sdListSel, ebx
    ;Keep it visible: 8 lines before it
    mov ecx, ebx
    sub ecx, 8
    .if SIGN?
      xor ecx, ecx
    .endif
    mov [xsi].sdListTop, ecx
    imul eax, ebx, sizeof DISKTOP
    lea xcx, [xsi].Tree.Top_
    add xcx, xax
    mov ebx, [xcx].DISKTOP.dNode
    OCall xsi.FlyTo, ebx
    mov [xsi].bDirty, TRUE
  .endif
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
; Purpose:    Read the inputs, move everything and draw a picture if something has changed.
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
  local qNow:QWORD, dTick:DWORD, r4Near:REAL4, r4High:REAL4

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
  mov dTick, $32($invoke(GetTickCount))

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
  mov [xsi].bPadMove, FALSE
  .if [xsi].bActive != FALSE
    OCall [xsi].Pad::XInputPad.Read, [xsi].r4Time
    mov [xsi].bPad, eax
    .if eax != FALSE
      OCall xsi.ReadPad
    .endif
    OCall xsi.ReadKeys
  .endif

  .if [xsi].dScreen == SCREEN_CITY
    ;Search: a short time after the last key
    .if [xsi].bFindLater != FALSE
      mov eax, dTick
      sub eax, [xsi].dFindTick
      .if eax >= TYPE_WAIT
        mov [xsi].bFindLater, FALSE
        mov [xsi].sdListTop, 0
        mov [xsi].sdListSel, -1
        OCall xsi.Refresh, TRUE
      .endif
    .endif
    ;The city grows while the disk is read
    .if [xsi].bWasReading != FALSE
      mov ebx, [xsi].Tree.bReading
      mov eax, dTick
      sub eax, [xsi].dBuildTick
      .if ebx == FALSE || eax >= [xsi].dBuildWait
        mov [xsi].bWasReading, ebx
        OCall xsi.Refresh, TRUE
        OCall [xsi].Tree::DiskTree.GetNode, 0
        .if [xax].DISKNODE.dFlags & NODE_LOCKED
          OCall xsi.Say, $OfsCStr("Windows does not allow reading this folder")
        .endif
      .endif
      mov eax, dTick
      sub eax, [xsi].dDrawTick
      .if eax >= 100                                    ;Number of the files
        mov [xsi].bDirty, TRUE
      .endif
    .endif
    .if [xsi].City.r4Moving != 0
      mov [xsi].bDirty, TRUE
    .endif
    .if [xsi].r4Mark != 0
      CountDown [xsi].r4Mark, [xsi].r4Time
      mov [xsi].bDirty, TRUE
      OCall [xsi].City::DiskCity.Move, [xsi].r4Time
    .elseif [xsi].City.r4Moving != 0
      OCall [xsi].City::DiskCity.Move, [xsi].r4Time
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
      OCall [xsi].City::DiskCity.GroundAt, [xsi].Focus.r4X, [xsi].Focus.r4Z
      movss r4High, xmm0
      Toward [xsi].r4Ground, r4High, $CReal4(8.0), [xsi].r4Time ;Follow the ground softly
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
  m2m [xsi].dDrawTick, dTick, eax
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
; Purpose:    Event procedure for WM_CHAR message: name for the search.
; Arguments:  Arg1: wParam, character.
;             Arg2: lParam, not used.
; Return:     xax = 0.

Method Application.OnChar, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_CITY
    mov eax, DWORD ptr wParam
    .if [xsi].bFind != FALSE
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
      .elseif eax >= 32 && eax != 127 && ecx < DISK_FIND_CHARS - 1
        mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
        mov CHR ptr [xdi + sizeof(CHR)*xcx + sizeof(CHR)], 0
        inc edx
      .endif
      .if edx != 0
        mov [xsi].bFindLater, TRUE
        mov [xsi].dFindTick, $32($invoke(GetTickCount))
        mov [xsi].bDirty, TRUE
      .endif
    .elseif eax == "/"
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_FIND, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: wParam, LOWORD = IDM_xxx.
;             Arg2: lParam, not used.
; Return:     xax = 0 if processed.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(DialogAbout), hIcon:HICON

  SetObject xsi
  mov [xsi].bDirty, TRUE
  movzx ebx, WORD ptr wParam
  .if ebx == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
  .elseif ebx == IDM_CHOOSE
    OCall xsi.AskFolder
  .elseif ebx == IDM_START
    OCall xsi.ShowStart
  .elseif ebx == IDM_FULL_SCREEN
    OCall xsi.ToggleFullScreen
  .elseif ebx == IDM_WATCH
    xor [xsi].bWatch, TRUE
    .if [xsi].bWatch == FALSE
      OCall [xsi].Updates::DiskUpdate.CloseWatch
    .elseif [xsi].dScreen == SCREEN_CITY
      OCall [xsi].Updates::DiskUpdate.Watch, addr [xsi].cRoot
      .if eax == FALSE
        OCall xsi.Say, $OfsCStr("This is no local drive: use F5")
      .elseif [xsi].Tree.bReading == FALSE
        OCall xsi.UseNode, [xsi].City.dRoot, IDP_READ   ;Something may have changed in the meantime
      .endif
    .endif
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
  .elseif ebx == IDM_TYPE || ebx == IDM_AGE
    sub ebx, IDM_TYPE
    mov [xsi].City.dColorMode, ebx
    .if [xsi].City.dBlocks != 0
      OCall [xsi].City::DiskCity.ColorAll
    .endif
  .elseif [xsi].dScreen == SCREEN_CITY
    .if ebx == IDM_READ
      OCall xsi.OpenFolder, addr [xsi].cRoot
    .elseif ebx == IDM_LEVEL
      OCall xsi.UseNode, [xsi].City.dRoot, IDP_READ
    .elseif ebx == IDM_UP
      OCall xsi.GoUp
    .elseif ebx == IDM_TOP
      OCall xsi.GoTop
    .elseif ebx == IDM_OVERVIEW
      OCall xsi.Overview, FALSE
    .elseif ebx == IDM_LIST
      xor [xsi].bShowList, TRUE
    .elseif ebx == IDM_FIND
      OCall xsi.ReleaseKeys
      mov [xsi].bFind, TRUE
      mov [xsi].bShowHelp, FALSE
    .elseif ebx == IDM_KEYS
      xor [xsi].bShowHelp, TRUE
    .endif
  .elseif ebx == IDM_READ || ebx == IDM_LEVEL
    OCall xsi.ReadDrives
  .elseif ebx == IDM_KEYS
    OCall xsi.Say, $OfsCStr("Up, down, Enter or a click choose a drive")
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
; Method:     Application.OnDropFiles
; Purpose:    Event procedure for WM_DROPFILES message: show the folder.
; Arguments:  Arg1: wParam, HDROP.
;             Arg2: lParam, not used.
; Return:     xax = 0.

Method Application.OnDropFiles, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cPath[ROOT_CHARS]:CHR

  SetObject xsi
  mov cPath[0], 0
  invoke DragQueryFileW, wParam, 0, addr cPath, ROOT_CHARS
  invoke DragFinish, wParam
  .if cPath[0] != 0
    OCall xsi.OpenFolder, addr cPath
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEnterMenu
; Purpose:    Event procedure for WM_ENTERMENULOOP message.
; Arguments:  Not used.
; Return:     xax = 0.

Method Application.OnEnterMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ReleaseKeys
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
; Purpose:    Draw the next picture, or wait if nothing changes.
; Arguments:  Arg1: Idle count, not used.
; Return:     eax = TRUE to be called again.

Method Application.OnIdle, uses xsi, xCount:XWORD
  local dWait:DWORD, hWaits[2]:HANDLE, dWaits:DWORD

  SetObject xsi
  .if [xsi].hWnd == 0
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.UpdateDisk
  mov dWait, 200                                        ;[ms]
  .if $invoke(IsIconic, [xsi].hWnd) == FALSE
    movss xmm0, [xsi].r4RenderMs
    comiss xmm0, r4NoWait                               ;Too slow for each refresh: do not wait
    .if CARRY? && [xsi].bDirty != FALSE
      invoke DwmFlush                                   ;Wait for the screen refresh
      .if eax != S_OK
        invoke Sleep, 10                                ;No desktop composition
      .endif
    .endif
    OCall xsi.NextPicture
    .if eax != FALSE                                    ;Movements go on without a pause
      .if [xsi].bMoving != FALSE || [xsi].City.r4Moving != 0 || [xsi].r4Mark != 0
        mov [xsi].bDirty, TRUE
      .endif
      mov eax, TRUE
      ExitMethod
    .endif
    .if [xsi].bActive != FALSE || [xsi].bWasReading != FALSE
      mov dWait, 25                                     ;The controller is read 40 times per second
    .endif
  .endif
  ;Changes on the disk and the thread that reads them
  mov dWaits, 0
  .if [xsi].dScreen == SCREEN_CITY && [xsi].Tree.bReading == FALSE
    .if [xsi].Updates.hThread != 0
      m2m hWaits[0], [xsi].Updates.hThread, xax
      inc dWaits
    .endif
    .if [xsi].Updates.hFolder != 0
      mov eax, dWaits
      mov xcx, [xsi].Updates.hEvent
      mov hWaits[sizeof(HANDLE)*xax], xcx
      inc dWaits
    .endif
  .endif
  invoke MsgWaitForMultipleObjects, dWaits, addr hWaits, FALSE, dWait, QS_ALLINPUT
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: wParam, virtual key.
;             Arg2: lParam, bit 30 = repetition.
; Return:     xax = 0.

Method Application.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, BYTE ptr wParam
  xor edi, edi                                          ;Command
  .if [xsi].dScreen == SCREEN_START
    mov ecx, [xsi].dRow
    .if ebx == VK_UP
      .if ecx == 0
        mov ecx, [xsi].dDrives
        inc ecx
      .endif
      dec ecx
      mov [xsi].dRow, ecx
      mov [xsi].bDirty, TRUE
    .elseif ebx == VK_DOWN
      inc ecx
      .if ecx > [xsi].dDrives
        xor ecx, ecx
      .endif
      mov [xsi].dRow, ecx
      mov [xsi].bDirty, TRUE
    .elseif ebx == VK_RETURN
      mov eax, DWORD ptr lParam
      .if !(eax & 40000000h)
        OCall xsi.UseNode, 0, FALSE                     ;Opens the drive of the line
      .endif
      jmp @@Exit
    .endif
  .elseif [xsi].bFind != FALSE
    .if ebx == VK_ESCAPE
      mov [xsi].bFind, FALSE
      mov [xsi].cFind[0], 0
      mov [xsi].bFindLater, FALSE
      mov [xsi].sdListTop, 0
      mov [xsi].sdListSel, -1
      OCall xsi.Refresh, TRUE
      jmp @@Exit
    .elseif ebx == VK_RETURN
      .if [xsi].bFindLater != FALSE
        mov [xsi].bFindLater, FALSE
        mov [xsi].sdListSel, -1
        OCall xsi.Refresh, TRUE
      .endif
      .if [xsi].cFind[0] == 0
        mov [xsi].bFind, FALSE
      .elseif [xsi].Tree.dTop == 0
        OCall xsi.Say, $OfsCStr("Nothing found")
      .else
        mov edi, 1
        .if [xsi].bKeys[VK_SHIFT] != FALSE
          mov edi, -1
        .endif
        OCall xsi.ListStep, edi
      .endif
      mov [xsi].bDirty, TRUE
      jmp @@Exit
    .elseif ebx == VK_BACK || ebx >= "A" && ebx <= "Z" || ebx >= "0" && ebx <= "9" || ebx == VK_SPACE
      jmp @@Exit                                        ;OnChar uses it
    .endif
  .endif
  mov [xsi + xbx].$Obj(Application).bKeys, TRUE

  mov eax, DWORD ptr lParam
  .if !(eax & 40000000h)                                ;Not a repetition
    .if ebx == VK_F1
      mov edi, IDM_KEYS
    .elseif ebx == VK_F3
      mov edi, IDM_INFO
    .elseif ebx == VK_F5
      mov edi, IDM_LEVEL
      .if [xsi].bKeys[VK_CONTROL] != FALSE
        mov edi, IDM_READ
      .endif
    .elseif ebx == VK_F11
      mov edi, IDM_FULL_SCREEN
    .elseif ebx == "O" && [xsi].bKeys[VK_CONTROL] != FALSE
      mov edi, IDM_CHOOSE
    .elseif ebx == "H"
      mov edi, IDM_CONTRAST
    .elseif [xsi].dScreen == SCREEN_CITY
      .if ebx == VK_BACK
        mov edi, IDM_UP
      .elseif ebx == VK_HOME
        mov edi, IDM_OVERVIEW
        .if [xsi].bKeys[VK_CONTROL] != FALSE
          mov edi, IDM_TOP
        .endif
      .elseif ebx == "L" || ebx == VK_TAB
        mov edi, IDM_LIST
      .elseif ebx == "C" || ebx == "T"
        mov edi, IDM_AGE
        .if [xsi].City.dColorMode == COLOR_AGE
          mov edi, IDM_TYPE
        .endif
      .elseif ebx == "F" && [xsi].bKeys[VK_CONTROL] != FALSE
        mov edi, IDM_FIND
      .elseif ebx == VK_ESCAPE
        .if [xsi].bShowHelp != FALSE
          mov edi, IDM_KEYS
        .elseif [xsi].cFind[0] != 0
          mov [xsi].cFind[0], 0
          OCall xsi.Refresh, TRUE
        .elseif [xsi].bShowList != FALSE
          mov edi, IDM_LIST
        .elseif [xsi].bFullScreen != FALSE
          mov edi, IDM_FULL_SCREEN
        .endif
        mov [xsi].City.dMarked, -1
        m2z [xsi].r4Mark
        mov [xsi].bDirty, TRUE
      .elseif ebx == VK_RETURN && [xsi].bShowList != FALSE
        OCall xsi.ListStep, 1
      .endif
    .endif
    .if edi != 0
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, xdi, 0
    .endif
  .endif
@@Exit:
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
  mov [xsi].bPadLook, FALSE
  MousePlace
  mov [xsi].sdDownX, eax
  mov [xsi].sdDownY, ecx
  mov [xsi].bDragged, FALSE
  mov [xsi].bDirty, TRUE
  .if [xsi].dScreen == SCREEN_CITY
    OCall xsi.UpdateHover
    m2m [xsi].dPartDown, [xsi].dPartHover, eax
    OCall xsi.ListAt, [xsi].sdMouseX, [xsi].sdMouseY
    mov ecx, eax
    Scaled UPPER_BAR
    .if ecx == -2 && SDWORD ptr eax <= [xsi].sdMouseY   ;Not in the upper bar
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
; Method:     Application.OnLButtonDbl
; Purpose:    Event procedure for WM_LBUTTONDBLCLK message: open the file of the first click.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, position.
; Return:     xax = 0.

Method Application.OnLButtonDbl, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_CITY
    MousePlace
    OCall xsi.UpdateHover
    m2m [xsi].dPartDown, [xsi].dPartHover, eax          ;Two fast clicks on a button
    mov ebx, [xsi].City.dHover
    .if ebx != -1
      imul eax, ebx, sizeof CITYBLOCK
      add xax, [xsi].City.pBlocks
      mov ebx, [xax].CITYBLOCK.dNode
      ;After a click on a district another building can be here: it must not be opened
      .if [xax].CITYBLOCK.dKind == KIND_FILE && ebx == [xsi].dClicked
        OCall xsi.UseNode, ebx, IDP_OPEN
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message: click.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, position.
; Return:     xax = 0.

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
      mov [xsi].dRow, eax
      OCall xsi.UseNode, 0, FALSE
    .endif
  .elseif dWasDrag == 0 && [xsi].dPartDown != 0
    OCall xsi.UpdateHover
    mov ebx, [xsi].dPartHover
    .if ebx == [xsi].dPartDown
      .if ebx & PART_NODE
        and ebx, not PART_NODE
        OCall xsi.Go, ebx
      .elseif ebx == IDM_FIND && [xsi].bFind != FALSE
        OCall xsi.PadKey, VK_ESCAPE                     ;Ends the search
      .else
        invoke PostMessage, [xsi].hWnd, WM_COMMAND, xbx, 0
      .endif
    .endif
    mov [xsi].dPartDown, 0
  .elseif [xsi].bShowHelp != FALSE
    mov [xsi].bShowHelp, FALSE
  .elseif dWasDrag == MK_LBUTTON && [xsi].bDragged == FALSE
    OCall xsi.UpdateHover
    mov ebx, [xsi].City.dHover
    .if ebx != -1 && ebx != 0
      imul eax, ebx, sizeof CITYBLOCK
      add xax, [xsi].City.pBlocks
      mov ebx, [xax].CITYBLOCK.dNode
      .if [xax].CITYBLOCK.dKind == KIND_FILE
        mov [xsi].dClicked, ebx
        mov [xsi].City.dMarked, ebx
        m2m [xsi].r4Mark, $CReal4(3.0), eax             ;[s]
      .elseif ebx != [xsi].City.dRoot
        OCall xsi.Go, ebx
      .endif
    .endif
  .elseif dWasDrag == 0
    OCall xsi.ListAt, [xsi].sdMouseX, [xsi].sdMouseY
    .if SDWORD ptr eax >= 0
      mov [xsi].sdListSel, eax
      imul eax, eax, sizeof DISKTOP
      lea xcx, [xsi].Tree.Top_
      add xcx, xax
      mov ebx, [xcx].DISKTOP.dNode
      OCall xsi.FlyTo, ebx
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
  mov [xsi].bPadLook, FALSE
  .if [xsi].dScreen == SCREEN_START
    OCall xsi.StartRowAt, [xsi].sdMouseX, [xsi].sdMouseY
    .if eax != -1 && eax != [xsi].dRow
      mov [xsi].dRow, eax
      mov [xsi].bDirty, TRUE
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
        ;The city follows the mouse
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
    .endif
  .else
    mov ebx, [xsi].City.dHover
    mov edi, [xsi].dPartHover
    m2m sdStepX, [xsi].sdListHover, eax                 ;No longer needed for the movement
    OCall xsi.UpdateHover
    mov eax, sdStepX
    .if ebx != -1 || [xsi].City.dHover != -1            ;The text follows the pointer
      mov [xsi].bDirty, TRUE
    .elseif edi != [xsi].dPartHover || eax != [xsi].sdListHover
      mov [xsi].bDirty, TRUE
    .endif
  .endif
  ACall xsi.OnMouseMove, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: wParam, HIWORD = distance.
;             Arg2: lParam, position on the screen.
; Return:     xax = 0.

Method Application.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  local sdSteps:SDWORD, r4Factor:REAL4, ptMouse:POINT

  SetObject xsi
  .if [xsi].dScreen == SCREEN_CITY
    movsx eax, SWORD ptr wParam[2]
    mov sdSteps, eax
    movsx eax, SWORD ptr lParam[0]
    mov ptMouse.x, eax
    movsx eax, SWORD ptr lParam[2]
    mov ptMouse.y, eax
    invoke ScreenToClient, [xsi].hWnd, addr ptMouse
    OCall xsi.ListAt, ptMouse.x, ptMouse.y
    .if eax != -2
      ;3 lines per step
      mov eax, sdSteps
      cdq
      mov ecx, 40                                       ;WHEEL_DELTA/3
      idiv ecx
      mov ecx, [xsi].sdListTop
      sub ecx, eax
      mov eax, [xsi].Tree.dTop
      sub eax, 5                                        ;5 lines stay visible at the end
      .if SDWORD ptr ecx > eax
        mov ecx, eax
      .endif
      .if SDWORD ptr ecx < 0
        xor ecx, ecx
      .endif
      mov [xsi].sdListTop, ecx
      mov [xsi].bDirty, TRUE
    .else
      cvtsi2ss xmm0, sdSteps
      mulss xmm0, $CReal4(-0.00175)                     ;exp(-120*0.00175) = 0.81 per step of the wheel
      movss r4Factor, xmm0
      invoke CityPower, $CReal4(2.7182818), r4Factor    ;2.718 = e
      movss r4Factor, xmm0
      m2m [xsi].r4Follow, $CReal4(9.0), eax
      OCall xsi.Zoom, r4Factor, TRUE
    .endif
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
; Purpose:    Event procedure for WM_RBUTTONUP message: menu of the building.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, position.
; Return:     xax = 0.

Method Application.OnRButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ptMouse:POINT, dNode:DWORD

  SetObject xsi
  MousePlace
  mov ptMouse.x, eax
  mov ptMouse.y, ecx
  mov ebx, [xsi].dDrag
  mov [xsi].dDrag, 0
  mov [xsi].bDirty, TRUE
  .if ebx != 0
    invoke ReleaseCapture
  .endif
  mov dNode, -1
  .if ebx == MK_RBUTTON && [xsi].bDragged == FALSE
    OCall xsi.UpdateHover
    mov eax, [xsi].City.dHover
    .if eax != -1
      imul eax, eax, sizeof CITYBLOCK
      add xax, [xsi].City.pBlocks
      m2m dNode, [xax].CITYBLOCK.dNode, ecx
    .endif
  .elseif ebx == 0
    OCall xsi.ListAt, [xsi].sdMouseX, [xsi].sdMouseY
    .if SDWORD ptr eax >= 0
      mov [xsi].sdListSel, eax
      imul eax, eax, sizeof DISKTOP
      lea xcx, [xsi].Tree.Top_
      add xcx, xax
      m2m dNode, [xcx].DISKTOP.dNode, eax
    .endif
  .endif
  .if dNode != -1
    invoke ClientToScreen, [xsi].hWnd, addr ptMouse
    OCall xsi.Popup, dNode, ptMouse.x, ptMouse.y
  .endif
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
          OCall xsi.DrawPicture                         ;The window is never empty
          invoke InvalidateRect, [xsi].hWnd, NULL, FALSE ;Windows would show only the new part of it
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OpenFolder
; Purpose:    Read a folder and show it.
; Arguments:  Arg1: -> Path, can be changed. The path of a file shows its folder.
; Return:     Nothing.

Method Application.OpenFolder, uses xbx xdi xsi, pFolder:POINTER
  local cPath[ROOT_CHARS + 4]:CHR, pFile:POINTER, cTitle[ROOT_CHARS + 32]:CHR

  SetObject xsi
  ;"D:\" in the command line arrives as D:" because \" is a quotation mark
  mov xbx, pFolder
  xor ecx, ecx
  .while CHR ptr [xbx + sizeof(CHR)*xcx] != 0
    .if CHR ptr [xbx + sizeof(CHR)*xcx] == 34           ;Quotation mark
      mov CHR ptr [xbx + sizeof(CHR)*xcx], 0
      .break
    .endif
    inc ecx
  .endw
  .if CHR ptr [xbx + sizeof CHR] == ":" && CHR ptr [xbx + 2*sizeof CHR] == 0
    mov ax, CHR ptr [xbx]                               ;"D:" would be the current folder of D:
    mov cPath[0], ax
    mov cPath[sizeof CHR], ":"
    mov cPath[2*sizeof CHR], "\"
    mov cPath[3*sizeof CHR], 0
    mov eax, 3
  .else
    invoke GetFullPathNameW, xbx, ROOT_CHARS, addr cPath, addr pFile
  .endif
  .if eax != 0 && eax < ROOT_CHARS
    mov ebx, eax
    invoke GetFileAttributesW, addr cPath
    .if eax != INVALID_FILE_ATTRIBUTES && !(eax & FILE_ATTRIBUTE_DIRECTORY)
      invoke PathRemoveFileSpecW, addr cPath
      mov ebx, $32($invoke(lstrlenW, addr cPath))
      mov eax, FILE_ATTRIBUTE_DIRECTORY
    .endif
    .if eax != INVALID_FILE_ATTRIBUTES
      .if ebx > 3 && cPath[sizeof(CHR)*xbx - sizeof(CHR)] == "\"
        mov cPath[sizeof(CHR)*xbx - sizeof(CHR)], 0
      .endif
      OCall [xsi].Updates::DiskUpdate.Cancel
      mov [xsi].dChanges, 0
      mov [xsi].bRootGone, FALSE
      .if [xsi].bWatch != FALSE                         ;First, so that no change is missed
        OCall [xsi].Updates::DiskUpdate.Watch, addr cPath
      .endif
      OCall [xsi].Tree::DiskTree.Start, addr cPath
      .if eax != FALSE
        invoke lstrcpynW, addr [xsi].cRoot, addr cPath, ROOT_CHARS
        invoke wsprintf, addr cTitle, $OfsCStr("%s - DiskView3D"), addr cPath
        invoke SetWindowText, [xsi].hWnd, addr cTitle
        mov [xsi].dScreen, SCREEN_CITY
        mov [xsi].cFind[0], 0
        mov [xsi].bFind, FALSE
        mov [xsi].bFindLater, FALSE
        mov [xsi].City.dMarked, -1
        mov [xsi].dClicked, -1
        mov [xsi].sdListTop, 0
        mov [xsi].sdListSel, -1
        mov [xsi].bWasReading, TRUE
        m2z [xsi].r4Message
        m2z [xsi].City.dRoot
        OCall xsi.Refresh, FALSE
        mov [xsi].dBuildWait, 150                       ;The first houses come soon
        OCall xsi.Overview, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  OCall xsi.Say, $OfsCStr("This folder can not be found")
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Overview
; Purpose:    Show the whole city.
; Arguments:  Arg1: TRUE: immediately, FALSE: fly there.
; Return:     Nothing.

Method Application.Overview, uses xsi, bNow:DWORD
  SetObject xsi
  movss xmm0, [xsi].City.r4Width
  mulss xmm0, r4MtHalf
  movss [xsi].GoalFocus.r4X, xmm0
  m2z [xsi].GoalFocus.r4Y
  movss xmm0, [xsi].City.r4Depth
  mulss xmm0, $CReal4(0.47)                             ;The middle, a little nearer to the front
  movss [xsi].GoalFocus.r4Z, xmm0
  ;The front edge has to fit into the width, everything into the height
  mov eax, [xsi].Camera.dSizeX
  .if eax == 0
    mov eax, 1
  .endif
  cvtsi2ss xmm1, eax
  cvtsi2ss xmm0, [xsi].Camera.dSizeY
  divss xmm0, xmm1
  mulss xmm0, [xsi].City.r4Width
  mulss xmm0, $CReal4(0.98)                             ;1/(2*0.55) = 0.91 and a small margin
  movss xmm1, [xsi].City.r4Depth
  mulss xmm1, $CReal4(0.33)                             ;The front edge is nearer than the middle
  addss xmm0, xmm1
  movss xmm1, [xsi].City.r4Depth
  mulss xmm1, $CReal4(1.12)                             ;Everything has to fit into the height too
  maxss xmm0, xmm1
  movss [xsi].r4GoalDist, xmm0
  m2m [xsi].r4GoalPitch, $CReal4(0.85), eax             ;49 degrees [radian]
  ;Nearest full turn
  fld [xsi].r4Yaw
  fdiv $CReal4(6.28318531)                              ;2*pi
  frndint
  fmul $CReal4(6.28318531)
  fstp [xsi].r4GoalYaw
  m2m [xsi].r4Follow, $CReal4(4.5), eax                 ;Speed of the flight
  .if bNow != FALSE
    VCopy [xsi].Focus, [xsi].GoalFocus
    m2m [xsi].r4Dist, [xsi].r4GoalDist, eax
    m2m [xsi].r4Yaw, [xsi].r4GoalYaw, eax
    m2m [xsi].r4Pitch, [xsi].r4GoalPitch, eax
  .endif
  mov [xsi].bMoving, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PadKey
; Purpose:    Press and release a key for a button of the game controller.
; Arguments:  Arg1: Virtual key.
; Return:     Nothing.

Method Application.PadKey, uses xbx xsi, dKey:DWORD
  SetObject xsi
  mov ebx, dKey
  invoke SendMessage, [xsi].hWnd, WM_KEYDOWN, xbx, 1
  invoke SendMessage, [xsi].hWnd, WM_KEYUP, xbx, 1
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
  movss xmm0, Target.r4Y
  maxss xmm0, [xsi].r4Ground
  movss Target.r4Y, xmm0
  VMad [xsi].Camera.Displacement, Target, AxisZ, r4Back
  .if [xsi].dScreen == SCREEN_CITY                      ;Not below the ground
    OCall [xsi].City::DiskCity.GroundAt, [xsi].Camera.Displacement.r4X, [xsi].Camera.Displacement.r4Z
    addss xmm0, $CReal4(1.6)                            ;Height of a man [m]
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
  addss xmm0, $CReal4(4600.0)                           ;Behind the city everything fades into the horizon
  movss [xsi].Camera.r4HazeEnd, xmm0
  m2m [xsi].Camera.r4HazeLimit, $CReal4(9000.0), eax    ;The sky is behind this distance
  .if [xsi].bContrast != FALSE
    m2z [xsi].Camera.r4HazeEnd                          ;No haze
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Popup
; Purpose:    Show the menu of a file or folder.
; Arguments:  Arg1: Number of the node.
;             Arg2-3: Position on the screen.
; Return:     Nothing.

Method Application.Popup, uses xbx xdi xsi, dNode:DWORD, sdX:SDWORD, sdY:SDWORD
  local dState:DWORD

  SetObject xsi
  OCall [xsi].Tree::DiskTree.GetNode, dNode
  xor edi, edi                                          ;First menu: file
  .if [xax].DISKNODE.dFlags & NODE_FOLDER
    inc edi
  .endif
  mov xbx, $invoke(GetSubMenu, [xsi].Menus.hContext, edi)
  .if xbx != 0
    mov dState, MF_ENABLED
    mov eax, dNode
    .if eax == [xsi].City.dRoot                         ;Already in this folder
      mov dState, MF_GRAYED
    .endif
    invoke EnableMenuItem, xbx, IDP_ENTER, dState       ;Only the menu for folders has it
    invoke TrackPopupMenu, xbx, TPM_RETURNCMD or TPM_RIGHTBUTTON, sdX, sdY, 0, [xsi].hWnd, NULL
    mov edi, eax
    .if edi != 0
      OCall xsi.UseNode, dNode, edi
    .endif
    mov [xsi].bDirty, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadDrives
; Purpose:    Make the list of the drives.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadDrives, uses xbx xdi xsi
  local dMask:DWORD, qCaller:QWORD, dKind:DWORD

  SetObject xsi
  mov [xsi].dDrives, 0
  mov dMask, $32($invoke(GetLogicalDrives))
  xor ebx, ebx
  lea xdi, [xsi].Drives
  .while ebx < DRIVE_COUNT
    bt dMask, ebx
    .if CARRY?
      invoke MemZero, xdi, sizeof DRIVEINFO
      lea eax, [xbx + "A"]
      mov [xdi].DRIVEINFO.cRoot[0], ax
      mov [xdi].DRIVEINFO.cRoot[sizeof CHR], ":"
      mov [xdi].DRIVEINFO.cRoot[2*sizeof CHR], "\"
      mov dKind, $32($invoke(GetDriveTypeW, xdi))
      .if eax == DRIVE_REMOTE                           ;The answer can take very long
        invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, $OfsCStr("Network drive")
        inc [xsi].dDrives
        add xdi, sizeof DRIVEINFO
      .else
        invoke GetDiskFreeSpaceExW, xdi, addr qCaller, addr [xdi].DRIVEINFO.qTotal, addr [xdi].DRIVEINFO.qFree
        .if eax != 0
          .if DWORD ptr [xdi].DRIVEINFO.qTotal[0] != 0 || DWORD ptr [xdi].DRIVEINFO.qTotal[4] != 0
            mov [xdi].DRIVEINFO.bKnown, TRUE
          .endif
          invoke GetVolumeInformationW, xdi, addr [xdi].DRIVEINFO.cLabel, 34, NULL, NULL, NULL, NULL, 0
          .if [xdi].DRIVEINFO.cLabel[0] == 0
            invoke StrCopy, addr [xdi].DRIVEINFO.cLabel, $OfsCStr("Drive")
          .endif
          inc [xsi].dDrives
          add xdi, sizeof DRIVEINFO
        .endif
      .endif
    .endif
    inc ebx
  .endw
  mov eax, [xsi].dRow
  .if eax > [xsi].dDrives
    mov [xsi].dRow, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadKeys
; Purpose:    Fly with the keys and with the sticks of the game controller.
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
  local r4Side:REAL4, r4Ahead:REAL4, r4Turn:REAL4, r4Tilt:REAL4, r4High:REAL4, r4Speed:REAL4, r4Sin:REAL4, r4Cos:REAL4, bAny:DWORD

  SetObject xsi
  .if [xsi].dScreen != SCREEN_CITY
    ExitMethod
  .endif
  m2z r4Side
  m2z r4Ahead
  m2z r4Turn
  m2z r4Tilt
  m2z r4High
  .if [xsi].bPad != FALSE
    m2m r4Side, [xsi].Pad.State.r4LX, eax
    m2m r4Ahead, [xsi].Pad.State.r4LY, eax
    m2m r4Turn, [xsi].Pad.State.r4RX, eax
    movss xmm0, [xsi].Pad.State.r4RY
    movss r4Tilt, xmm0
    movss xmm0, [xsi].Pad.State.r4LT
    subss xmm0, [xsi].Pad.State.r4RT
    movss r4High, xmm0
    mov eax, r4Side
    or eax, r4Ahead
    or eax, r4Turn
    or eax, r4Tilt
    or eax, r4High
    and eax, 7FFFFFFFh
    .if eax != 0
      mov [xsi].bPadLook, TRUE
    .endif
  .endif
  .if [xsi].bKeys[VK_CONTROL] == FALSE
    KeyPair r4Side, VK_RIGHT, "D", VK_LEFT, "A"
    KeyPair r4Ahead, VK_UP, "W", VK_DOWN, "S"
    KeyPair r4Turn, "E", "E", "Q", "Q"
    KeyPair r4High, VK_PRIOR, VK_SUBTRACT, VK_NEXT, VK_ADD
  .endif
  mov eax, r4Side
  or eax, r4Ahead
  or eax, r4Turn
  or eax, r4Tilt
  or eax, r4High
  and eax, 7FFFFFFFh
  .if eax == 0
    ExitMethod
  .endif

  m2m [xsi].r4Follow, $CReal4(9.0), eax                 ;Softer than the mouse
  mov [xsi].bMoving, TRUE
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
  movss xmm0, r4Tilt
  mulss xmm0, xmm1
  mulss xmm0, $CReal4(-1.1)                             ;Up and down: radian per second
  addss xmm0, [xsi].r4GoalPitch
  Clamp $CReal4(0.1), $CReal4(1.52)                     ;Between flat and straight down [radian]
  movss [xsi].r4GoalPitch, xmm0
  .if r4High != 0
    movss xmm0, r4High
    mulss xmm0, r4Speed
    mulss xmm0, $CReal4(1.4)                            ;Factor 4 per second
    movss r4High, xmm0
    invoke CityPower, $CReal4(2.7182818), r4High        ;2.718 = e
    movss r4High, xmm0
    OCall xsi.Zoom, r4High, FALSE
  .endif

  ;Slow above a street, fast high above the city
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
  movss xmm1, [xsi].City.r4Width
  addss xmm1, $CReal4(200.0)                            ;The view may leave the city a little [m]
  minss xmm0, xmm1
  maxss xmm0, $CReal4(-200.0)
  movss [xsi].GoalFocus.r4X, xmm0
  movss xmm0, r4Ahead
  mulss xmm0, r4Cos
  movss xmm1, r4Side
  mulss xmm1, r4Sin
  subss xmm0, xmm1
  addss xmm0, [xsi].GoalFocus.r4Z
  movss xmm1, [xsi].City.r4Depth
  addss xmm1, $CReal4(200.0)
  minss xmm0, xmm1
  maxss xmm0, $CReal4(-200.0)
  movss [xsi].GoalFocus.r4Z, xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadPad
; Purpose:    Use the buttons of the game controller.
; Arguments:  None.
; Return:     Nothing.

PAD_UP              equ   BIT00
PAD_DOWN            equ   BIT01

Method Application.ReadPad, uses xbx xdi xsi
  local dButton:DWORD

  SetObject xsi
  m2m dButton, [xsi].Pad.State.dPressed, eax
  ;The stick chooses once per movement
  xor ebx, ebx
  movss xmm0, [xsi].Pad.State.r4LY
  comiss xmm0, r4MtHalf
  .if !CARRY? && !ZERO?
    or ebx, PAD_UP
  .endif
  comiss xmm0, $CReal4(-0.5)                            ;Half way
  .if CARRY?
    or ebx, PAD_DOWN
  .endif
  mov edi, [xsi].dPadStick
  mov [xsi].dPadStick, ebx
  not edi
  and edi, ebx

  xor ebx, ebx                                          ;Key
  .if [xsi].dScreen == SCREEN_START
    .if (dButton & XINPUT_GAMEPAD_DPAD_UP) || (edi & PAD_UP)
      mov ebx, VK_UP
    .elseif (dButton & XINPUT_GAMEPAD_DPAD_DOWN) || (edi & PAD_DOWN)
      mov ebx, VK_DOWN
    .elseif dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_START)
      mov ebx, VK_RETURN
    .endif
  .elseif dButton != 0
    mov [xsi].bPadLook, TRUE
    mov [xsi].bDirty, TRUE
    .if dButton & XINPUT_GAMEPAD_A
      OCall xsi.UpdateHover
      mov eax, [xsi].City.dHover
      .if eax != -1 && eax != 0
        imul eax, eax, sizeof CITYBLOCK
        add xax, [xsi].City.pBlocks
        mov edi, [xax].CITYBLOCK.dNode
        .if [xax].CITYBLOCK.dKind == KIND_FILE
          OCall xsi.FlyTo, edi
        .elseif edi != [xsi].City.dRoot
          OCall xsi.Go, edi
        .endif
      .endif
    .elseif dButton & XINPUT_GAMEPAD_B
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_UP, 0
    .elseif dButton & XINPUT_GAMEPAD_X
      mov ebx, "C"
    .elseif dButton & XINPUT_GAMEPAD_Y
      mov ebx, VK_TAB
    .elseif dButton & XINPUT_GAMEPAD_START
      mov ebx, VK_HOME
    .elseif dButton & (XINPUT_GAMEPAD_DPAD_DOWN or XINPUT_GAMEPAD_DPAD_UP)
      .if [xsi].bShowList != FALSE
        mov edi, 1
        .if dButton & XINPUT_GAMEPAD_DPAD_UP
          mov edi, -1
        .endif
        OCall xsi.ListStep, edi
      .endif
    .endif
  .endif
  .if ebx != 0
    OCall xsi.PadKey, ebx
  .endif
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
; Method:     Application.Refresh
; Purpose:    Search again and make a new layout of the same folder.
; Arguments:  Arg1: TRUE: move the buildings to their new places.
; Return:     Nothing.

Method Application.Refresh, uses xbx xsi, bSmooth:DWORD
  local dBegin:DWORD

  SetObject xsi
  mov dBegin, $32($invoke(GetTickCount))
  OCall [xsi].Tree::DiskTree.Find, [xsi].City.dRoot, addr [xsi].cFind
  xor eax, eax
  .if [xsi].cFind[0] != 0
    inc eax
  .endif
  mov [xsi].City.bSearch, eax
  mov [xsi].dSigns, 0                                   ;They belong to the old buildings
  OCall [xsi].City::DiskCity.Build, [xsi].City.dRoot, bSmooth
  mov ebx, $32($invoke(GetTickCount))
  mov [xsi].dBuildTick, ebx
  sub ebx, dBegin
  imul ebx, ebx, 12                                     ;Large disks: not more than 1/12 of the time
  .if ebx < BUILD_WAIT
    mov ebx, BUILD_WAIT
  .endif
  mov [xsi].dBuildWait, ebx
  mov [xsi].bDirty, TRUE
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
; Purpose:    Set the colors of the texts, the panels and the city.
; Arguments:  None.
; Return:     Nothing.
; Note:       High contrast: the texts and panels get the colors of the theme of Windows. Without such a
;             theme they are black, white and yellow. The city is always shown on black.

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
    invoke MemClone, addr [xsi].Colors, offset NormalColors, sizeof DISKCOLORS
    mov [xsi].Camera.dBackColor, 00182030h              ;Dark blue, seldom seen
  .else
    invoke MemClone, addr [xsi].Colors, offset ContrastColors, sizeof DISKCOLORS
    mov [xsi].Camera.dBackColor, 0
    mov dTextBack, 0
    .if [xsi].bWinContrast != FALSE
      WinColor COLOR_WINDOW, dPanel, dRule, dGauge, dFolderSign, dFileSign
      WinColor COLOR_WINDOWTEXT, dEdge, dSlider, dFolderEdge, dFileEdge
      WinColor COLOR_HIGHLIGHT, dLine, dHover
      WinColor COLOR_HOTLIGHT, dFocus, dGaugeFull, dSignMark
      WinText COLOR_WINDOWTEXT, dBright, dNormal, dSoft, dPlain
      WinText COLOR_HIGHLIGHTTEXT, dLineText, dHoverText
      WinText COLOR_HOTLIGHT, dGold, dAlert, dTitle
      mov dTextBack, $32($invoke(GetSysColor, COLOR_WINDOW))
    .endif
  .endif
  m2m [xsi].City.bContrast, [xsi].bContrast, eax
  .if [xsi].City.dBlocks != 0
    OCall [xsi].City::DiskCity.ColorAll
  .endif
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
  ShowCheck IDM_WATCH, bWatch
  ShowCheck IDM_INFO, bShowInfo
  ShowCheck IDM_CONTRAST, bContrast
  ShowCheck IDM_FULL_SCREEN, bFullScreen
  mov eax, [xsi].City.dColorMode
  add eax, IDM_TYPE
  mov dState, eax
  invoke CheckMenuRadioItem, xbx, IDM_TYPE, IDM_AGE, dState, MF_BYCOMMAND
  mov dState, MF_ENABLED
  .if [xsi].dScreen != SCREEN_CITY
    mov dState, MF_GRAYED
  .endif
  for Item, <IDM_UP, IDM_TOP, IDM_OVERVIEW, IDM_LIST, IDM_FIND>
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
; Purpose:    Show the list of the drives.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowStart, uses xsi
  SetObject xsi
  OCall [xsi].Updates::DiskUpdate.Cancel
  mov [xsi].dChanges, 0
  mov [xsi].bRootGone, FALSE
  OCall [xsi].Tree::DiskTree.Stop
  mov [xsi].bWasReading, FALSE
  mov [xsi].dScreen, SCREEN_START
  mov [xsi].bShowHelp, FALSE
  mov [xsi].bFind, FALSE
  mov [xsi].cFind[0], 0
  mov [xsi].City.dBlocks, 0
  mov [xsi].dParts, 0
  mov [xsi].dPartDown, 0
  mov [xsi].City.dHover, -1
  mov [xsi].City.dMarked, -1
  mov [xsi].City.bSearch, FALSE
  m2z [xsi].City.r4Moving
  m2z [xsi].r4Mark
  m2z [xsi].r4Yaw
  mov [xsi].bMoving, FALSE
  OCall xsi.ReadDrives
  invoke SetWindowText, [xsi].hWnd, offset szAppTitle
  OCall xsi.ShowChecks
  mov [xsi].bDirty, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartRow
; Purpose:    Get the height of a line of the start screen.
; Arguments:  None.
; Return:     eax = height, so that all drives have a place.

Method Application.StartRow, uses xbx xsi
  SetObject xsi
  Scaled DRIVE_TOP + 40
  mov ecx, [xsi].Camera.dSizeY
  sub ecx, eax
  mov eax, ecx
  xor edx, edx
  mov ecx, [xsi].dDrives
  inc ecx
  div ecx
  mov ebx, eax
  Scaled DRIVE_LINE
  .if eax > ebx
    mov eax, ebx
  .endif
  .if eax < 12
    mov eax, 12
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartRowAt
; Purpose:    Find the line of the start screen below a point.
; Arguments:  Arg1: x.
;             Arg2: y.
; Return:     eax = line, -1 = none.

Method Application.StartRowAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  Scaled 320
  mov ecx, [xsi].Camera.dSizeX
  shr ecx, 1
  sub ecx, sdX
  .if SIGN?
    neg ecx
  .endif
  .if ecx > eax
    mov eax, -1
    ExitMethod
  .endif
  Scaled DRIVE_TOP
  mov ebx, sdY
  sub ebx, eax
  .if SIGN?
    mov eax, -1
    ExitMethod
  .endif
  OCall xsi.StartRow
  mov ecx, eax
  mov eax, ebx
  xor edx, edx
  div ecx
  .if eax > [xsi].dDrives
    mov eax, -1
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
  c2m WC.lpszClassName, offset szDiskApp, xax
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
; Method:     Application.UpdateDisk
; Purpose:    Show the changes on the disk.
; Arguments:  None.
; Return:     Nothing.

Method Application.UpdateDisk, uses xbx xsi
  SetObject xsi
  .if [xsi].dScreen != SCREEN_CITY
    ExitMethod
  .endif
  OCall [xsi].Updates::DiskUpdate.Poll, [xsi].City.dRoot
  OCall [xsi].Updates::DiskUpdate.Step
  mov ebx, eax
  .if ebx & UPDATE_GONE
    OCall xsi.Say, $OfsCStr("This folder does not exist any more")
    mov [xsi].Updates.bManual, FALSE
  .elseif ebx & UPDATE_READY
    OCall xsi.Say, $OfsCStr("The folder was read again")
  .endif
  mov eax, ebx
  and eax, APPLY_NEW or APPLY_SIZE
  .if eax != 0
    or [xsi].dChanges, eax
    mov [xsi].dParts, 0                                 ;The folders may have other numbers now
    mov [xsi].dPartHover, 0
    mov [xsi].dPartDown, 0
    mov [xsi].bDirty, TRUE
  .endif

  .if [xsi].dChanges != 0
    .if [xsi].bRootGone == FALSE && !(ebx & UPDATE_READY)
      ;Large disks: only a small part of the time, and not while something moves
      .if [xsi].bMoving != FALSE || [xsi].City.r4Moving != 0 || [xsi].dDrag != 0
        ExitMethod
      .endif
      mov eax, [xsi].dBuildWait
      lea ebx, [eax + 2*eax]
      .if !([xsi].dChanges & APPLY_NEW) && ebx < SIZE_WAIT
        mov ebx, SIZE_WAIT
      .endif
      invoke GetTickCount
      sub eax, [xsi].dBuildTick
      .if eax < ebx
        ExitMethod
      .endif
    .endif
    mov [xsi].dChanges, 0
    OCall xsi.Refresh, TRUE
    .if [xsi].bRootGone != FALSE
      mov [xsi].bRootGone, FALSE
      OCall xsi.Overview, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UpdateHover
; Purpose:    Find the block below the pointer.
; Arguments:  None.
; Return:     Nothing.

Method Application.UpdateHover, uses xbx xdi xsi
  local dSign:DWORD

  SetObject xsi
  mov [xsi].City.dHover, -1
  mov [xsi].dPartHover, 0
  mov [xsi].sdListHover, -1
  .if [xsi].dScreen == SCREEN_CITY && [xsi].Camera.dSizeY != 0 && [xsi].City.dBlocks != 0
    mov ebx, [xsi].sdMouseX
    mov edi, [xsi].sdMouseY
    .if [xsi].bPadLook != FALSE
      mov ebx, [xsi].Camera.dSizeX
      shr ebx, 1
      mov edi, [xsi].Camera.dSizeY
      shr edi, 1
    .else
      OCall xsi.ListAt, ebx, edi
      .if eax != -2
        mov [xsi].sdListHover, eax
        ExitMethod
      .endif
      ;Buttons and folders of the upper bar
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
      Scaled UPPER_BAR
      mov ecx, [xsi].Camera.dSizeY
      sub ecx, edi
      mov edx, eax
      shr edx, 1                                        ;Bar with the colors
      .if SDWORD ptr edi < eax || SDWORD ptr ecx < edx
        ExitMethod
      .endif
      ;A sign stands for its folder or file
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
          mov eax, [xsi + sizeof(DWORD)*xax].$Obj(Application).SignBlocks
          .if eax < [xsi].City.dBlocks
            mov [xsi].City.dHover, eax
          .endif
          ExitMethod
        .endif
        inc dSign
      .endw
    .endif
    OCall [xsi].City::DiskCity.Pick, addr [xsi].Camera, ebx, edi
    mov [xsi].City.dHover, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UseNode
; Purpose:    Do something with a file or folder. Start screen: open the drive of the line.
; Arguments:  Arg1: Number of the node.
;             Arg2: IDP_xxx.
; Return:     Nothing.

Method Application.UseNode, uses xbx xdi xsi, dNode:DWORD, dAction:DWORD
  local Sei:SHELLEXECUTEINFOW, dChars:DWORD, hMem:HANDLE, bDone:DWORD, xBytes:XWORD, cPath[4]:CHR

  SetObject xsi
  .if [xsi].dScreen == SCREEN_START
    mov eax, [xsi].dRow
    .if eax == [xsi].dDrives
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_CHOOSE, 0
    .else
      imul eax, eax, sizeof DRIVEINFO
      lea xcx, [xsi].Drives
      add xcx, xax
      mov xax, XWORD ptr [xcx]
      mov XWORD ptr cPath, xax
if TARGET_BITNESS eq 32
      mov eax, DWORD ptr [xcx + 4]
      mov DWORD ptr cPath[4], eax
endif
      OCall xsi.OpenFolder, addr cPath
      OCall xsi.ShowChecks
    .endif
    ExitMethod
  .endif
  .if dAction == IDP_ENTER
    OCall xsi.Go, dNode
    ExitMethod
  .endif
  .if dAction == IDP_READ
    .if [xsi].Tree.bReading != FALSE
      OCall xsi.Say, $OfsCStr("The first reading is not ready yet")
    .else
      mov [xsi].Updates.bManual, TRUE
      OCall [xsi].Updates::DiskUpdate.Mark, dNode, NODE_DEEP
      mov [xsi].bDirty, TRUE
    .endif
    ExitMethod
  .endif

  invoke VirtualAlloc, NULL, 2*DISK_PATH_CHARS, MEM_COMMIT or MEM_RESERVE, PAGE_READWRITE
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  mov bDone, FALSE
  OCall [xsi].Tree::DiskTree.GetPath, dNode, xbx, DISK_PATH_CHARS
  mov dChars, eax
  .if eax != 0
    .if dAction == IDP_OPEN
      OCall xsi.ReleaseKeys
      invoke MemZero, addr Sei, sizeof Sei
      mov Sei.cbSize, sizeof Sei
      m2m Sei.hwnd, [xsi].hWnd, xax
      mov Sei.lpFile, xbx
      mov Sei.nShow, SW_SHOWNORMAL
      invoke ShellExecuteExW, addr Sei                  ;Windows shows its own message after an error
      mov bDone, TRUE
    .elseif dAction == IDP_EXPLORER
      invoke ILCreateFromPathW, xbx
      .if xax != NULL
        mov xdi, xax
        invoke SHOpenFolderAndSelectItems, xdi, 0, NULL, 0
        .if eax == S_OK
          mov bDone, TRUE
        .endif
        invoke ILFree, xdi
      .endif
    .elseif dAction == IDP_COPY
      mov eax, dChars
      inc eax
      add eax, eax
      mov xBytes, xax
      mov hMem, $invoke(GlobalAlloc, GMEM_MOVEABLE, xBytes)
      .if xax != 0
        mov xdi, $invoke(GlobalLock, hMem)
        invoke MemClone, xdi, xbx, DWORD ptr xBytes
        invoke GlobalUnlock, hMem
        invoke OpenClipboard, [xsi].hWnd
        .if eax != 0
          invoke EmptyClipboard
          invoke SetClipboardData, CF_UNICODETEXT, hMem
          .if xax != 0
            mov bDone, TRUE
          .endif
          invoke CloseClipboard
        .endif
        .if bDone == FALSE
          invoke GlobalFree, hMem
        .else
          OCall xsi.Say, $OfsCStr("The path is in the clipboard")
        .endif
      .endif
    .endif
  .endif
  .if bDone == FALSE
    OCall xsi.Say, $OfsCStr("That did not work")
  .endif
  invoke VirtualFree, xbx, 0, MEM_RELEASE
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
    OCall [xsi].City::DiskCity.Pick, addr [xsi].Camera, [xsi].sdMouseX, [xsi].sdMouseY
    .if eax != -1
      for Axis, <X, Z>
        movss xmm0, [xsi].City.Hit.r4&Axis
        subss xmm0, [xsi].GoalFocus.r4&Axis
        mulss xmm0, r4Rest
        addss xmm0, [xsi].GoalFocus.r4&Axis
        movss [xsi].GoalFocus.r4&Axis, xmm0
      endm
      movss xmm0, [xsi].City.Hit.r4Y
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
MethodEnd
