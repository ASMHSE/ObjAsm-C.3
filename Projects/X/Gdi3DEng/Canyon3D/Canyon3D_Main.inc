; ==================================================================================================
; Title:      Canyon3D_Main.inc
; Author:     G. Friedrich
; Version:    See Canyon3D.asm
; Purpose:    ObjAsm Canyon3D Application: window, inputs, menu, display and high scores.
; ==================================================================================================


CLSSTYLE            equ   0
APPSTYLE            equ   WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN
APPEXSTYLE          equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH        equ   1280                          ;Sizes in pixels at 96 DPI
CLIENT_HEIGHT       equ   720
MIN_WIDTH           equ   860                           ;The page "How to fly" needs this size
MIN_HEIGHT          equ   600
HUD_MARGIN          equ   18                            ;Distance of the texts to the edge [pixel], see dMargin

SCREEN_MENU         equ   0                             ;The computer flies in the background
SCREEN_GAME         equ   1
SCREEN_SCORES       equ   2
SCREEN_NAME         equ   3                             ;Name for the high scores

ROW_START           equ   0                             ;Lines of the menu
ROW_HELP            equ   1
ROW_WORLD           equ   2
ROW_LEVEL           equ   3
ROW_INVERT          equ   4
ROW_SOUND           equ   5
ROW_SCORES          equ   6
ROW_EXIT            equ   7
ROW_COUNT           equ   8

HELP_LINES          equ   9                             ;Table of the page "How to fly"
HELP_NOTES          equ   4
CLICK_WAIT          equ   1000                          ;A click acts so long after the end of the game [ms]
MOUSE_WAKE          equ   6                             ;The mouse steers after this movement [pixel]

SCORE_MAGIC         equ   3148434Dh                     ;"MCH1"
SCORE_COUNT         equ   8
NAME_CHARS          equ   14                            ;Longest name
FILE_OK             equ   0
FILE_MISSING        equ   1
FILE_DAMAGED        equ   2

CANYONSCORE struc
  cName         CHR       NAME_CHARS + 2 dup(?)
  dScore        DWORD     ?
  dWorld        DWORD     ?                             ;Reached
  dLevel        DWORD     ?
CANYONSCORE ends

CANYONSCORES struc
  dMagic        DWORD     ?
  dFileSize     DWORD     ?
  dCheck        DWORD     ?                             ;Check sum of everything behind it
  bInvert       DWORD     ?                             ;Option of the player
  Entries       CANYONSCORE SCORE_COUNT dup({})
CANYONSCORES ends

CStr szCanyonApp, "OAC_Canyon3D"

Object Application, ApplicationID, NeoApp               ;Window with the menu in its caption
  StaticMethod      AdaptSize
  StaticMethod      ChangeRow,    SDWORD
  RedefineMethod    Done
  StaticMethod      DrawHelp
  StaticMethod      DrawHud
  StaticMethod      DrawInfo
  StaticMethod      DrawMenu
  StaticMethod      DrawPicture
  StaticMethod      DrawScores
  StaticMethod      EndGame
  RedefineMethod    Init
  StaticMethod      IsInPicture,  LPARAM
  StaticMethod      NameKey,      DWORD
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
  StaticMethod      ReadPad
  StaticMethod      ReadScores
  StaticMethod      ReleaseKeys
  StaticMethod      RowAt,        LPARAM
  StaticMethod      ShakePad
  StaticMethod      SetPart,          REAL4
  StaticMethod      ShowChecks
  StaticMethod      ShowMenu
  StaticMethod      ShowPicture,  HDC
  StaticMethod      StartGame
  StaticMethod      StopLoops
  StaticMethod      StoreScore
  StaticMethod      Startup
  StaticMethod      ToggleFullScreen
  StaticMethod      ToggleHelp
  StaticMethod      UpdateMouse

  VirtualEvent      OnChar,       WM_CHAR
  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnEnterMenu,  WM_ENTERMENULOOP
  VirtualEvent      OnGetMinMaxInfo, WM_GETMINMAXINFO
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButton,    WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,  WM_LBUTTONUP
  VirtualEvent      OnMouseMove,  WM_MOUSEMOVE
  VirtualEvent      OnRButton,    WM_RBUTTONDOWN
  VirtualEvent      OnSetCursor,  WM_SETCURSOR
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP
  VirtualEvent      OnWheel,      WM_MOUSEWHEEL

  Embed     Menu,   NeoMenu
  Embed     Scene,  D3Scene                             ;D3Engine objects of the game
  Embed     Camera, D3RasterCamera                      ;Size of the window
  Embed     Small,  D3RasterCamera                      ;Smaller picture for slow processors, see AdaptSize
  Embed     Light,  SceneLight                          ;Second pass over the picture
  Embed     Land,   CanyonLand
  Embed     Models, CanyonModels
  Embed     Effects, CanyonEffects
  Embed     Sound,  SoundMixer
  Embed     Pad,    XInputPad                           ;Game controller
  Embed     Game,   CanyonGame

  DefineVariable    bReady,       DWORD,    FALSE       ;Everything is loaded
  DefineVariable    r4Time,       REAL4,    0.0         ;Time step of this picture [s]
  DefineVariable    qCounter,     QWORD,    0
  DefineVariable    qFrequency,   QWORD,    1
  DefineVariable    r4RenderMs,   REAL4,    0.0         ;Average time to draw a picture
  DefineVariable    r4Part,       REAL4,    1.0         ;Size of the calculated picture, 1 = window
  DefineVariable    dSlow,        DWORD,    0           ;Number of slow or fast pictures one after the other
  DefineVariable    dFast,        DWORD,    0
  DefineVariable    dLook,        DWORD,    -1          ;THEME_xxx that Light shows
  DefineVariable    r4StepMs,     REAL4,    16.0        ;Average time between pictures
  DefineVariable    bActive,      DWORD,    FALSE
  DefineVariable    bPause,       DWORD,    FALSE
  DefineVariable    bFullScreen,  DWORD,    FALSE
  DefineVariable    bShowInfo,    DWORD,    FALSE
  DefineVariable    bSoundOn,     DWORD,    TRUE
  DefineVariable    dWorld,       DWORD,    0           ;The game begins here
  DefineVariable    dScreen,      DWORD,    SCREEN_MENU
  DefineVariable    dRow,         DWORD,    ROW_START
  DefineVariable    bPad,         DWORD,    FALSE       ;A game controller is connected
  DefineVariable    bPadUsed,     DWORD,    FALSE       ;The controller was used after the last key or click
  DefineVariable    bPadText,     DWORD,    FALSE       ;The texts name the buttons of the controller
  DefineVariable    dPadStick,    DWORD,    0           ;PAD_xxx, directions of the left stick in the menu
  DefineVariable    r4PadHit,     REAL4,    0.0         ;Values of the last picture, for the vibration
  DefineVariable    r4PadShake,   REAL4,    0.0
  DefineVariable    r4PadHeal,    REAL4,    0.0
  DefineVariable    sdMouseX,     SDWORD,   0           ;Pointer in the picture
  DefineVariable    sdMouseY,     SDWORD,   0
  DefineVariable    sdRestX,      SDWORD,   0           ;Pointer when the mouse did not steer
  DefineVariable    sdRestY,      SDWORD,   0
  DefineVariable    bMouse,       DWORD,    FALSE       ;The mouse steers, until a key or the controller steers
  DefineVariable    bMouseHeld,   DWORD,    FALSE       ;The pointer stays in the window and is hidden
  DefineVariable    dPlayTick,    DWORD,    0           ;Last time without the page for the name [ms]
  DefineVariable    bTrigger,     DWORD,    FALSE       ;Left mouse button
  DefineVariable    r4Steered,    REAL4,    0.0         ;How long the player has steered [s]
  DefineVariable    bHelp,        DWORD,    FALSE       ;Page "How to fly"
  DefineVariable    bHelpPause,   DWORD,    FALSE       ;The page has stopped the game
  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    dMargin,      DWORD,    HUD_MARGIN  ;HUD_MARGIN in the DPI of the window
  DefineVariable    hTextFont,    HFONT,    0
  DefineVariable    hBigFont,     HFONT,    0
  DefineVariable    hHugeFont,    HFONT,    0
  DefineVariable    xSavedStyle,  XWORD,    0
  DefineVariable    Placement,    WINDOWPLACEMENT,  {}
  DefineVariable    dSavedDpi,    DWORD,    96          ;DPI that belongs to Placement
  DefineVariable    bRestore,     DWORD,    FALSE       ;The window gets the old place back
  DefineVariable    dNewRank,     DWORD,    -1          ;Line of the new high score
  DefineVariable    cPlayerName,  CHR,      NAME_CHARS + 2 dup(0)
  DefineVariable    Scores,       CANYONSCORES,     {}
  DefineVariable    bKeys,        BYTE,     256 dup(FALSE)
ObjectEnd

.const
r4MaxStep         REAL4     0.05                        ;Longest time step of a picture [s]
r4Average         REAL4     0.05
r8Thousand        REAL8     1000.0                      ;ms per second
r4NoWait          REAL4     13.0                        ;[ms]
r4Thousand        REAL4     1000.0

CStr szTexGround,    "TEX_GROUND"
CStr szTexCliff,     "TEX_CLIFF"
CStr szTexHull,      "TEX_HULL"
CStr szTexPlain,     "TEX_PLAIN"
align @WordSize
TextureNames      POINTER   offset szTexGround, offset szTexCliff, offset szTexHull, offset szTexPlain

CStr szWorld0,    "Red canyon"
CStr szWorld1,    "Snowy mountains"
CStr szWorld2,    "Dark gorge"
CStr szLevel0,    "Easy"
CStr szLevel1,    "Medium"
CStr szLevel2,    "Hard"
CStr szRowStart,  "Start"
CStr szRowHelp,   "How to fly"
CStr szRowWorld,  "Begin in"
CStr szRowLevel,  "Difficulty"
CStr szRowInvert, "Up means"
CStr szRowSound,  "Sound"
CStr szRowScores, "High scores"
CStr szRowExit,   "Exit"
CStr szNothing,   ""
CStr szHelp00,    ""
CStr szHelp01,    "Keyboard"
CStr szHelp02,    "Mouse"
CStr szHelp03,    "Controller"
CStr szHelp10,    "Turn left, right"
CStr szHelp11,    "Left, Right or A, D"
CStr szHelp12,    "move left, right"
CStr szHelp13,    "left stick or cross"
CStr szHelp20,    "Nose up, down"
CStr szHelp21,    "Up, Down or W, S"
CStr szHelp22,    "move up, down"
CStr szHelp23,    "left stick or cross"
CStr szHelp30,    "Cannon"
CStr szHelp31,    "Space"
CStr szHelp32,    "left button"
CStr szHelp33,    "RT"
CStr szHelp40,    "Missile"
CStr szHelp41,    "Ctrl or E"
CStr szHelp42,    "right button"
CStr szHelp43,    "A or X"
CStr szHelp50,    "Faster, slower"
CStr szHelp51,    "Shift, X"
CStr szHelp52,    "-"
CStr szHelp53,    "LT, B"
CStr szHelp60,    "Barrel roll left, right"
CStr szHelp61,    "Q, R"
CStr szHelp62,    "wheel down, up"
CStr szHelp63,    "LB, RB"
CStr szHelp70,    "Pause"
CStr szHelp71,    "Esc"
CStr szHelp72,    "-"
CStr szHelp73,    "Start"
CStr szHelp80,    "This page"
CStr szHelp81,    "F1"
CStr szHelp82,    "-"
CStr szHelp83,    "Back"
CStr szNote0,     "The jet always flies forward, you only steer. Hold a key and it turns, release it and it flies level again."
CStr szNote1,     "Mouse: the yellow mark is your stick. The further from the middle, the more it turns. In the middle: straight on."
CStr szNote2,     "The mouse steers as soon as you move it, a steering key takes over again. Esc sets the mouse free."
CStr szNote3,     "Up and down can be exchanged in the menu: Up means nose up or nose down."
CStr szBoss0,     "Red Aces"
CStr szBoss1,     "Gunship"
CStr szBoss2,     "Fortress"
align @WordSize
WorldNames        POINTER   offset szWorld0, offset szWorld1, offset szWorld2
LevelNames        POINTER   offset szLevel0, offset szLevel1, offset szLevel2
BossNames         POINTER   offset szBoss0, offset szBoss1, offset szBoss2
RowNames          POINTER   offset szRowStart, offset szRowHelp, offset szRowWorld, offset szRowLevel
                  POINTER   offset szRowInvert, offset szRowSound, offset szRowScores, offset szRowExit
align @WordSize
HelpTable         POINTER   offset szHelp00, offset szHelp01, offset szHelp02, offset szHelp03
                  POINTER   offset szHelp10, offset szHelp11, offset szHelp12, offset szHelp13
                  POINTER   offset szHelp20, offset szHelp21, offset szHelp22, offset szHelp23
                  POINTER   offset szHelp30, offset szHelp31, offset szHelp32, offset szHelp33
                  POINTER   offset szHelp40, offset szHelp41, offset szHelp42, offset szHelp43
                  POINTER   offset szHelp50, offset szHelp51, offset szHelp52, offset szHelp53
                  POINTER   offset szHelp60, offset szHelp61, offset szHelp62, offset szHelp63
                  POINTER   offset szHelp70, offset szHelp71, offset szHelp72, offset szHelp73
                  POINTER   offset szHelp80, offset szHelp81, offset szHelp82, offset szHelp83
HelpNotes         POINTER   offset szNote0, offset szNote1, offset szNote2, offset szNote3

.code

; --------------------------------------------------------------------------------------------------
; Procedure:  CanyonCheckSum
; Purpose:    Calculate the check sum of a memory block.
; Arguments:  Arg1: -> Memory.
;             Arg2: Size in BYTEs.
; Return:     eax = Check sum.

CanyonCheckSum proc uses xbx, pMem:POINTER, dSize:DWORD
  mov xbx, pMem
  mov ecx, dSize
  mov eax, 811C9DC5h                                    ;FNV-1a hash: start value
  .while ecx != 0
    movzx edx, BYTE ptr [xbx]
    xor eax, edx
    imul eax, eax, 16777619                             ;FNV-1a hash: prime number
    inc xbx
    dec ecx
  .endw
  ret
CanyonCheckSum endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CanyonFilePath
; Purpose:    Get the path of a file in the folder of the EXE.
; Arguments:  Arg1: -> Buffer, MAX_PATH + 32 characters.
;             Arg2: -> File name with a leading backslash.
; Return:     Nothing.

CanyonFilePath proc pBuffer:POINTER, pName:POINTER
  invoke GetModuleFileName, 0, pBuffer, MAX_PATH
  invoke PathRemoveFileSpec, pBuffer
  invoke StrCat, pBuffer, pName
  ret
CanyonFilePath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CanyonWriteFile
; Purpose:    Write a file in the folder of the EXE. The old file is only replaced after success.
; Arguments:  Arg1: -> File name with a leading backslash.
;             Arg2: -> Data. They begin with magic number, size and check sum. The last two are set here.
;             Arg3: Size in BYTEs.
; Return:     eax = TRUE if succeeded.

CanyonWriteFile proc uses xbx, pName:POINTER, pData:POINTER, dSize:DWORD
  local cPath[MAX_PATH + 32]:CHR, cTemp[MAX_PATH + 32]:CHR, hFile:HANDLE, dWritten:DWORD, dResult:DWORD, dRest:DWORD

  mov xbx, pData
  m2m [xbx].CANYONSCORES.dFileSize, dSize, eax
  sub eax, 12                                           ;Without the first 3 DWORDs
  mov dRest, eax
  lea xax, [xbx + 12]
  invoke CanyonCheckSum, xax, dRest
  mov [xbx].CANYONSCORES.dCheck, eax
  invoke CanyonFilePath, addr cPath, pName
  invoke CanyonFilePath, addr cTemp, $OfsCStr("\Canyon3D_Scores.tmp")
  mov dResult, FALSE
  invoke CreateFile, addr cTemp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    mov dWritten, 0
    invoke WriteFile, hFile, xbx, dSize, addr dWritten, NULL
    invoke CloseHandle, hFile
    mov eax, dWritten
    .if eax == dSize
      invoke MoveFileEx, addr cTemp, addr cPath, MOVEFILE_REPLACE_EXISTING
      .if eax != 0
        mov dResult, TRUE
      .endif
    .endif
    .if dResult == FALSE
      invoke DeleteFile, addr cTemp
    .endif
  .endif
  mov eax, dResult
  ret
CanyonWriteFile endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CanyonReadFile
; Purpose:    Read and check a file in the folder of the EXE.
; Arguments:  Arg1: -> File name with a leading backslash.
;             Arg2: -> Buffer.
;             Arg3: Size in BYTEs.
;             Arg4: Magic number.
; Return:     eax = FILE_xxx.

CanyonReadFile proc uses xbx, pName:POINTER, pData:POINTER, dSize:DWORD, dMagic:DWORD
  local cPath[MAX_PATH + 32]:CHR, hFile:HANDLE, dRead:DWORD, dFileSize:DWORD, dRest:DWORD

  mov xbx, pData
  invoke CanyonFilePath, addr cPath, pName
  invoke CreateFile, addr cPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax == INVALID_HANDLE_VALUE
    mov eax, FILE_MISSING
    ret
  .endif
  mov hFile, xax
  mov dRead, 0
  mov dFileSize, $32($invoke(GetFileSize, hFile, NULL))
  .if eax == dSize
    invoke ReadFile, hFile, xbx, dSize, addr dRead, NULL
  .endif
  invoke CloseHandle, hFile
  mov eax, dRead
  mov ecx, dMagic
  .if eax == dSize && ecx == [xbx].CANYONSCORES.dMagic && eax == [xbx].CANYONSCORES.dFileSize
    sub eax, 12                                         ;Without the first 3 DWORDs
    mov dRest, eax
    lea xax, [xbx + 12]
    invoke CanyonCheckSum, xax, dRest
    .if eax == [xbx].CANYONSCORES.dCheck
      mov eax, FILE_OK
      ret
    .endif
  .endif
  mov eax, FILE_DAMAGED
  ret
CanyonReadFile endp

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
  for Item, <hTextFont, hBigFont, hHugeFont>
    .if [xsi].Item != 0
      invoke DeleteObject, [xsi].Item
    .endif
  endm
  .if [xsi].Menu.hMenu != 0                             ;0 = no window
    mov [xsi].Menu.dClientBar, TRUE                     ;FALSE in full screen. Done destroys the menu only with TRUE
    OCall [xsi].Menu::NeoMenu.Done
  .endif
  .if [xsi].bReady != FALSE
    OCall [xsi].Game::CanyonGame.Done
    OCall [xsi].Pad::XInputPad.Done
    OCall [xsi].Sound::SoundMixer.Done
  .endif
  OCall [xsi].Effects::CanyonEffects.Done
  OCall [xsi].Models::CanyonModels.Done
  OCall [xsi].Land::CanyonLand.Done
  OCall [xsi].Light::SceneLight.Done
  OCall [xsi].Small::D3RasterCamera.Done
  OCall [xsi].Camera::D3RasterCamera.Done
  OCall [xsi].Scene::D3Scene.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  WriteShadowText
; Purpose:    Write a line of text with a dark shadow.
; Arguments:  Arg1: Device context.
;             Arg2: -> Text.
;             Arg3: -> RECT.
;             Arg4: DT_xxx.
;             Arg5: Color.
; Return:     Nothing.

WriteShadowText proc uses xbx, hDC:HDC, pText:POINTER, pRect:POINTER, dFormat:DWORD, dColor:DWORD
  local Rct:RECT

  mov xbx, pRect
  s2s Rct, RECT ptr [xbx], xmm0, xmm1, xax, xcx
  invoke OffsetRect, addr Rct, 2, 2
  or dFormat, DT_SINGLELINE or DT_NOPREFIX
  invoke SetTextColor, hDC, $RGB(0, 0, 0)
  invoke DrawText, hDC, pText, -1, addr Rct, dFormat
  invoke SetTextColor, hDC, dColor
  invoke DrawText, hDC, pText, -1, pRect, dFormat
  ret
WriteShadowText endp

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
; Purpose:    Choose the text for the device that was used last: keyboard and mouse or game controller.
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
  imul eax, Row, 46                                     ;;Distance of two lines
  add eax, 250                                          ;;Upper edge of the first line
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
    comiss xmm0, $CReal4(21.0)                          ;Much too slow: do not wait so long
    .if !CARRY?
      add [xsi].dSlow, 2
    .endif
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
    maxss xmm0, $CReal4(0.50)                           ;Not smaller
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
  local cText[256]:CHR, Rct:RECT, dFps:DWORD, dMs10:DWORD, dTenth:DWORD, sdValue:SDWORD, dColor:DWORD, pHint:POINTER, sdHigh:SDWORD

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

  .if [xsi].dScreen != SCREEN_GAME
    .if [xsi].dScreen == SCREEN_MENU
      OCall xsi.DrawMenu
    .else
      OCall xsi.DrawScores
    .endif
    invoke GdiFlush
    ExitMethod
  .endif

  ;Score, right side
  invoke SelectObject, xbx, [xsi].hBigFont
  FullRect 12
  invoke wsprintf, addr cText, $OfsCStr("%u"), [xsi].Game.dScore
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(255, 255, 255)
  Scaled 40
  add Rct.top, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  .if [xsi].Game.dChain > 1
    invoke wsprintf, addr cText, $OfsCStr("Chain x%u"), [xsi].Game.dChain
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(255, 206, 70)
  .endif

  ;Speed and height, left side
  FullRect 12
  Scaled 58
  sub Rct.bottom, eax
  fld [xsi].Game.Jet.r4Speed
  fmul r4GmKmh
  fistp sdValue
  fld [xsi].Game.Jet.r4Ground
  fistp sdHigh
  mov dColor, $RGB(255, 255, 255)
  .if [xsi].Game.Jet.bBoost != FALSE
    mov dColor, $RGB(255, 206, 70)
  .endif
  invoke wsprintf, addr cText, $OfsCStr("%u km/h    %u m"), sdValue, sdHigh
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, dColor
  Scaled 28
  sub Rct.bottom, eax
  invoke wsprintf, addr cText, $OfsCStr("Jets %u"), [xsi].Game.dLives
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, $RGB(220, 226, 236)

  ;Final opponent
  .if [xsi].Game.bBoss != FALSE
    FullRect 34
    mov eax, [xsi].Game.dWorld
    lea xcx, BossNames
    mov xdi, [xcx + sizeof(POINTER)*xax]
    invoke WriteShadowText, xbx, xdi, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 150, 120)
  .endif

  ;Points
  .if [xsi].Game.r4Gain != 0 && [xsi].Game.dState == STATE_FLY && [xsi].bPause == FALSE
    FullRect 196
    mov xdi, [xsi].Game.pGainText
    invoke wsprintf, addr cText, $OfsCStr("%s  +%u"), xdi, [xsi].Game.dGain
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 226, 130)
  .endif
  .if [xsi].Game.bWarning != FALSE && [xsi].Game.dState == STATE_FLY
    FullRect 466
    SelectHint pHint, "Missile: roll with Q, R or the wheel", "Missile: roll with LB, RB, Q, R or the wheel"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 90, 70)
  .endif
  .if [xsi].Game.r4Message != 0 && [xsi].Game.pMessage != NULL
    FullRect 92
    invoke WriteShadowText, xbx, [xsi].Game.pMessage, addr Rct, DT_CENTER or DT_TOP, $RGB(150, 255, 190)
  .endif

  ;Middle
  FullRect 170
  .if [xsi].bPause != FALSE
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("Pause"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    Scaled 106
    add Rct.top, eax
    invoke SelectObject, xbx, [xsi].hTextFont
    SelectHint pHint, "Esc or click: go on    F1: how to fly    F2: new game    Enter: menu", \
               "A or click: go on    Back: how to fly    Y: new game    B: menu"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
  .elseif [xsi].Game.dState == STATE_OVER
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("Game over"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 110, 80)
  .elseif [xsi].Game.dState == STATE_VICTORY
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("The fortress is destroyed"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
    Scaled 106
    add Rct.top, eax
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke wsprintf, addr cText, $OfsCStr("%u hits    %u points"), [xsi].Game.dKills, [xsi].Game.dScore
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
  .elseif [xsi].Game.dState == STATE_WON
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("Mission completed"), addr Rct, DT_CENTER or DT_TOP, $RGB(150, 255, 170)
  .elseif [xsi].Game.dState == STATE_DEAD
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, $OfsCStr("The jet is lost"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 110, 80)
  .elseif [xsi].Game.Jet.Pos.r4Z < 443B8000h            ;750 m: name of the mission
    invoke SelectObject, xbx, [xsi].hHugeFont
    mov eax, [xsi].Game.dWorld
    lea xcx, WorldNames
    mov xdi, [xcx + sizeof(POINTER)*xax]
    invoke WriteShadowText, xbx, xdi, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
  .elseif [xsi].Game.bPilot != FALSE
    FullRect 60
    invoke SelectObject, xbx, [xsi].hTextFont
    invoke WriteShadowText, xbx, $OfsCStr("The computer flies    F6: fly yourself"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
  .endif

  .if [xsi].bPause == FALSE && [xsi].Game.bPilot == FALSE
    invoke SelectObject, xbx, [xsi].hTextFont
    FullRect 12
    SelectHint pHint, "F1: how to fly", "F1 or Back: how to fly"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_LEFT or DT_TOP, $RGB(220, 226, 236)

    ;Until the player has steered for a second
    mov eax, [xsi].r4Steered                            ;Not negative: compare like integers
    .if eax < 3F800000h && [xsi].Game.dState == STATE_FLY  ;1.0
      invoke SelectObject, xbx, [xsi].hBigFont
      FullRect 272
      SelectHint pHint, "Steer with the arrow keys or move the mouse", "Steer with the left stick, the arrow keys or the mouse"
      invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    .endif

    ;Keys, only at the start
    .if [xsi].Game.Jet.Pos.r4Z < 44E10000h              ;1800 m
      invoke SelectObject, xbx, [xsi].hTextFont
      FullRect 12
      Scaled 62
      sub Rct.bottom, eax
      .if [xsi].bPad != FALSE
        invoke WriteShadowText, xbx, $OfsCStr("Left stick: fly    RT: cannon    A: missile    LT: faster    B: slower    LB, RB: roll    Start: pause"), \
                                addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
        Scaled 24
        sub Rct.bottom, eax
      .endif
      invoke WriteShadowText, xbx, $OfsCStr("Mouse: fly    Left button: cannon    Right button: missile    Wheel: roll"), \
                              addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
      Scaled 24
      sub Rct.bottom, eax
      invoke WriteShadowText, xbx, $OfsCStr("Arrows or W A S D: fly    Space: cannon    Ctrl or E: missile    Shift: faster    X: slower    Q, R: roll    Esc: pause"), \
                              addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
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
  local Rct:RECT, dColor:DWORD, pLabel:POINTER, pValue:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  FullRect 84
  invoke SelectObject, xbx, [xsi].hHugeFont
  invoke WriteShadowText, xbx, $OfsCStr("Canyon3D"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
  invoke SelectObject, xbx, [xsi].hBigFont
  xor edi, edi
  .while edi < ROW_COUNT
    lea xax, RowNames
    m2m pLabel, [xax + sizeof(POINTER)*xdi], xcx
    c2m pValue, offset szNothing, xax
    .if edi == ROW_WORLD
      mov eax, [xsi].dWorld
      lea xcx, WorldNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_LEVEL
      mov eax, [xsi].Game.dLevel
      lea xcx, LevelNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_INVERT
      c2m pValue, $OfsCStr("nose up"), xax
      .if [xsi].Scores.bInvert != FALSE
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

  ;Table with four columns, 1000 wide
  invoke SelectObject, xbx, [xsi].hTextFont
  lea xdi, HelpTable
  mov dLine, 0
  .while dLine < HELP_LINES
    imul eax, dLine, 34                                 ;Distance of two lines
    add eax, 158                                        ;Upper edge of the table
    imul eax, [xsi].dUnit
    shr eax, 4
    mov sdTop, eax
    mov ecx, [xsi].Camera.dSizeX
    shr ecx, 1
    Scaled 480                                          ;Half of the table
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
    imul eax, dLine, 30                                 ;Distance of two lines
    add eax, 492                                        ;Upper edge of the notes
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
  SelectHint pText, "Esc, Enter or click: close", "A, Esc, Enter or click: close"
  invoke WriteShadowText, xbx, pText, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawScores
; Purpose:    Write the high scores or the input of a name.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawScores, uses xbx xdi xsi
  local cText[128]:CHR, Rct:RECT, dColor:DWORD, dPlace:DWORD, pHint:POINTER, sdLeft:SDWORD, sdRight:SDWORD, pName:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  FullRect 60
  invoke SelectObject, xbx, [xsi].hHugeFont
  .if [xsi].dScreen == SCREEN_NAME
    invoke WriteShadowText, xbx, $OfsCStr("New high score"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
    invoke SelectObject, xbx, [xsi].hBigFont
    FullRect 200
    invoke wsprintf, addr cText, $OfsCStr("%u points"), [xsi].Game.dScore
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    FullRect 270
    invoke WriteShadowText, xbx, $OfsCStr("Your name"), addr Rct, DT_CENTER or DT_TOP, $RGB(200, 210, 224)
    FullRect 316
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke wsprintf, addr cText, $OfsCStr("%s_"), addr [xsi].cPlayerName
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(150, 255, 170)
    SelectHint pHint, "Write with the keyboard    Enter or click: store", "Up, down: letter    Right: next    Left: remove    A: store"
  .else
    invoke WriteShadowText, xbx, $OfsCStr("High scores"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
    invoke SelectObject, xbx, [xsi].hBigFont
    mov eax, [xsi].Camera.dSizeX
    shr eax, 1
    mov sdLeft, eax
    mov sdRight, eax
    Scaled 370
    sub sdLeft, eax
    add sdRight, eax
    FullRect 190
    lea xdi, [xsi].Scores.Entries
    mov dPlace, 0
    .while dPlace < SCORE_COUNT
      .break .if [xdi].CANYONSCORE.dScore == 0
      mov dColor, $RGB(236, 238, 244)
      mov eax, dPlace
      .if eax == [xsi].dNewRank
        mov dColor, $RGB(150, 255, 170)
      .endif
      inc eax
      mov dPlace, eax
      lea xax, [xdi].CANYONSCORE.cName
      mov pName, xax
      invoke wsprintf, addr cText, $OfsCStr("%u.  %s"), dPlace, pName
      m2m Rct.left, sdLeft, eax
      m2m Rct.right, sdRight, eax
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, dColor
      invoke wsprintf, addr cText, $OfsCStr("%u"), [xdi].CANYONSCORE.dScore
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, dColor
      Scaled 330
      add Rct.left, eax
      mov eax, [xdi].CANYONSCORE.dWorld
      .if eax < WORLD_COUNT
        lea xcx, WorldNames
        m2m pName, [xcx + sizeof(POINTER)*xax], xdx
        invoke SelectObject, xbx, [xsi].hTextFont
        Scaled 10
        add Rct.top, eax
        invoke WriteShadowText, xbx, pName, addr Rct, DT_LEFT or DT_TOP, $RGB(190, 200, 214)
        Scaled 10
        sub Rct.top, eax
        invoke SelectObject, xbx, [xsi].hBigFont
      .endif
      Scaled 44
      add Rct.top, eax
      add xdi, sizeof CANYONSCORE
    .endw
    .if dPlace == 0
      invoke WriteShadowText, xbx, $OfsCStr("None yet"), addr Rct, DT_CENTER or DT_TOP, $RGB(200, 210, 224)
    .endif
    SelectHint pHint, "Enter or click: menu", "A, Enter or click: menu"
  .endif
  FullRect 0
  Scaled 34
  sub Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawHud
; Purpose:    Draw crosshair, target, shield, missiles and the bar of the final opponent.
; Arguments:  None.
; Return:     Nothing.

HudBox macro X:req, Y:req, CX_:req, CY_:req, Color:req
  OCall [xsi].Camera::D3RasterCamera.FillBox, X, Y, CX_, CY_, Color
endm

HudBar macro X:req, Y:req, Value:req, Total:req, Color:req  ;;Bar with the size dWidth x dHigh
  HudBox X, Y, dWidth, dHigh, 00202028h                 ;;Dark background of the bar
  mov eax, dWidth
  sub eax, 4
  mov dPart, eax
  fild dPart
  fmul Value
  fdiv Total
  fistp dPart
  mov eax, dHigh
  sub eax, 4
  mov dInner, eax
  mov eax, X
  add eax, 2
  mov sdX, eax
  mov eax, Y
  add eax, 2
  mov sdYIn, eax
  .if dPart != 0
    HudBox sdX, sdYIn, dPart, dInner, Color
  .endif
endm

Method Application.DrawHud, uses xbx xdi xsi
  local dWidth:DWORD, dHigh:DWORD, dPart:DWORD, dInner:DWORD, sdX:SDWORD, sdYIn:SDWORD, sdLeft:SDWORD, sdTop:SDWORD, dColor:DWORD
  local Point:D3Vector, Pt[4]:REAL4, dCount:DWORD, sdSize:SDWORD, sdRight:SDWORD, sdBottom:SDWORD, sdLong:SDWORD, dIndex:DWORD

  SetObject xsi
  lea xdi, [xsi].Game.Jet

  .if [xsi].Game.dState == STATE_FLY
    ;Crosshair: two points on the line of sight
    for Item, <230.0, 700.0>
      VMad Point, [xdi].FLYER.Pos, [xdi].FLYER.Pose.AxisZ, $CReal4(Item)
      .if $invoke(ScreenPoint, addr [xsi].Camera, addr Point, addr Pt) != FALSE
        cvttss2si eax, Pt[0]
        mov sdX, eax
        cvttss2si eax, Pt[4]
        mov sdYIn, eax
        mov eax, [xsi].dUnit
        .if $CReal4(Item) > 43AF0000h                   ;350
          shr eax, 1
        .endif
        mov sdSize, eax
        shr eax, 1
        mov sdLong, eax
        mov eax, sdX
        sub eax, sdSize
        mov sdLeft, eax
        mov eax, sdYIn
        sub eax, sdSize
        mov sdTop, eax
        HudBox sdLeft, sdYIn, sdLong, 2, 0080FFB0h
        HudBox sdX, sdTop, 2, sdLong, 0080FFB0h
        mov eax, sdX
        add eax, sdLong
        mov sdLeft, eax
        mov eax, sdYIn
        add eax, sdLong
        mov sdTop, eax
        HudBox sdLeft, sdYIn, sdLong, 2, 0080FFB0h
        HudBox sdX, sdTop, 2, sdLong, 0080FFB0h
      .endif
    endm

    ;Corners around all targets, the selected one is yellow, locked: red
    lea xbx, [xsi].Game.Units
    mov dIndex, 1
    .while dIndex <= GAME_UNITS
      .if [xbx].UNIT.dKind != KIND_NONE
        imul eax, [xbx].UNIT.dKind, sizeof KINDDATA
        lea xcx, KindTable
        .if [xcx + xax].KINDDATA.bTarget != FALSE && !([xbx].UNIT.dKind == KIND_CORE && [xbx].UNIT.dState == 0)
          .if $invoke(ScreenPoint, addr [xsi].Camera, addr [xbx].UNIT.Pos, addr Pt) != FALSE
            movss xmm0, Pt[8]
            comiss xmm0, $CReal4(1700.0)                ;Farther away there are no corners [m]
            .if CARRY?
              movss xmm0, Pt[12]                        ;Pixels per meter
              mulss xmm0, [xbx].UNIT.r4Radius
              cvttss2si eax, xmm0
              mov ecx, [xsi].dUnit
              shr ecx, 1
              .if SDWORD ptr eax < ecx
                mov eax, ecx
              .endif
              mov sdSize, eax
              shr eax, 1
              .if eax > [xsi].dUnit
                mov eax, [xsi].dUnit
              .endif
              mov sdLong, eax
              mov dColor, 0090A0A8h                     ;Gray
              mov eax, dIndex
              .if eax == [xsi].Game.dTarget
                mov dColor, 00FFE050h                   ;Yellow
                .if [xsi].Game.r4Lock == 3F800000h && [xdi].FLYER.dMissiles != 0 ;3F800000h = 1.0: locked
                  mov dColor, 00FF4030h                 ;Red
                .endif
              .endif
              cvttss2si eax, Pt[0]
              mov ecx, eax
              sub eax, sdSize
              mov sdLeft, eax
              add ecx, sdSize
              mov sdRight, ecx
              cvttss2si eax, Pt[4]
              mov ecx, eax
              sub eax, sdSize
              mov sdTop, eax
              add ecx, sdSize
              mov sdBottom, ecx
              HudBox sdLeft, sdTop, sdLong, 2, dColor
              HudBox sdLeft, sdTop, 2, sdLong, dColor
              mov eax, sdRight
              sub eax, sdLong
              mov sdX, eax
              HudBox sdX, sdTop, sdLong, 2, dColor
              HudBox sdRight, sdTop, 2, sdLong, dColor
              HudBox sdLeft, sdBottom, sdLong, 2, dColor
              HudBox sdX, sdBottom, sdLong, 2, dColor
              mov eax, sdBottom
              sub eax, sdLong
              mov sdYIn, eax
              HudBox sdLeft, sdYIn, 2, sdLong, dColor
              HudBox sdRight, sdYIn, 2, sdLong, dColor
            .endif
          .endif
        .endif
      .endif
      add xbx, sizeof UNIT
      inc dIndex
    .endw
  .endif

  ;Stick of the mouse: line from the middle to the pointer
  .if [xsi].bMouseHeld != FALSE
    Scaled 5
    mov dHigh, eax
    mov dCount, 0
    .while dCount <= 4
      mov eax, [xsi].Camera.dSizeX
      shr eax, 1
      mov ecx, [xsi].sdMouseX
      sub ecx, eax
      imul ecx, dCount
      sar ecx, 2                                        ;dCount quarters of the way
      add eax, ecx
      mov sdX, eax
      mov eax, [xsi].Camera.dSizeY
      shr eax, 1
      mov ecx, [xsi].sdMouseY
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
      HudBox sdX, sdYIn, dWidth, dWidth, 00FFCE46h      ;Yellow
      inc dCount
    .endw
  .endif

  ;Shield
  Scaled 14
  mov dHigh, eax
  Scaled 204
  mov dWidth, eax
  m2m sdLeft, [xsi].dMargin, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, 16
  sub eax, dHigh
  mov sdTop, eax
  mov dColor, 0040D0A0h                                 ;Green
  mov eax, [xdi].FLYER.r4Shield                         ;Not negative: compare like integers
  .if eax < 41F00000h                                   ;30
    mov dColor, 00FF5038h                               ;Red
  .elseif eax < 42700000h                               ;60
    mov dColor, 00F0C040h                               ;Yellow
  .endif
  HudBar sdLeft, sdTop, [xdi].FLYER.r4Shield, r4GmFull, dColor

  ;Missiles
  Scaled 24
  sub sdTop, eax
  mov dCount, 0
  .while dCount < GAME_MISSILES
    mov dColor, 00303038h                               ;Used
    mov eax, dCount
    .if eax < [xdi].FLYER.dMissiles
      mov dColor, 00F0F0F4h                             ;Still there
    .endif
    Scaled 9                                            ;Width of a missile
    mov dPart, eax
    HudBox sdLeft, sdTop, dPart, dHigh, dColor
    Scaled 17                                           ;Distance to the next one
    add sdLeft, eax
    inc dCount
  .endw

  ;Final opponent
  .if [xsi].Game.bBoss != FALSE && [xsi].Game.r4BossFull != 0
    Scaled 460
    mov dWidth, eax
    mov ecx, [xsi].Camera.dSizeX
    sub ecx, eax
    shr ecx, 1
    mov sdLeft, ecx
    mov sdTop, 16
    HudBar sdLeft, sdTop, [xsi].Game.r4BossNow, [xsi].Game.r4BossFull, 00FF6040h
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPicture
; Purpose:    Draw the view of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPicture, uses xbx xdi xsi
  local qBegin:QWORD, qEnd:QWORD, dTint:DWORD, sdY:SDWORD, dWidth:DWORD, dHigh:DWORD, sdLeft:SDWORD, r4Step:REAL4
  local pCam:$ObjPtr(D3RasterCamera), pLook:POINTER

  SetObject xsi
  .if [xsi].Camera.pPixels == NULL
    ExitMethod
  .endif
  invoke QueryPerformanceCounter, addr qBegin
  m2m r4Step, [xsi].r4Time, eax
  OCall [xsi].Game::CanyonGame.PlaceCamera, addr [xsi].Camera, r4Step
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
  mov eax, [xsi].Land.dTheme
  .if eax != [xsi].dLook                                ;Another landscape
    mov [xsi].dLook, eax
    imul eax, eax, sizeof SCENELOOK
    lea xcx, LandLooks
    add xcx, xax
    mov pLook, xcx
    OCall [xsi].Light::SceneLight.SetLook, pLook
  .endif
  OCall xdi::D3RasterCamera.BeginScene
  OCall [xsi].Light::SceneLight.Prepare, pCam
  OCall [xsi].Game::CanyonGame.Draw, pCam, addr [xsi].Light
  OCall xdi::D3RasterCamera.EndScene
  OCall [xsi].Light::SceneLight.Draw, pCam, [xsi].Land.r4Clock
  .if [xsi].Effects.r4Bolt != 0                         ;Lightning
    fld [xsi].Effects.r4Bolt
    fmul $CReal4(48.0)                                  ;Brightest flash, 0..255
    fistp dTint
    imul eax, dTint, 00010101h                          ;The same for blue, green and red
    mov dTint, eax
    OCall xdi::D3RasterCamera.Tint, FALSE, dTint
  .endif
  OCall [xsi].Game::CanyonGame.DrawLights, pCam, r4Step
  .if [xsi].Small.pPixels != NULL
    OCall [xsi].Light::SceneLight.Enlarge, addr [xsi].Small, addr [xsi].Camera
  .endif
  lea xdi, [xsi].Game.Jet

  .if [xsi].bPause != FALSE || [xsi].dScreen != SCREEN_GAME
    OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00080818h ;Dark blue
    .if [xsi].bHelp != FALSE                            ;Darker, there is much to read
      OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00080818h
    .endif
  .else
    ;Red after a hit, green after supplies
    fld [xdi].FLYER.r4Hit
    fmul $CReal4(110.0)                                 ;Red, 0..255
    fistp dTint
    shl dTint, 16
    fld [xdi].FLYER.r4Heal
    fmul $CReal4(80.0)                                  ;Green, 0..255
    fistp sdY
    mov eax, sdY
    shl eax, 8
    or dTint, eax
    .if dTint != 0
      OCall [xsi].Camera::D3RasterCamera.Tint, FALSE, dTint
    .endif
    OCall xsi.DrawHud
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
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xdi xsi

  SetObject xsi
  ACall xsi.Init
  OCall [xsi].Scene::D3Scene.Init, xsi
  OCall [xsi].Camera::D3RasterCamera.Init, xsi
  OCall [xsi].Small::D3RasterCamera.Init, xsi
  OCall [xsi].Light::SceneLight.Init, xsi
  for Item, <Camera, Small>                             ;See Common\SceneLight.inc
    m2z [xsi].Item.r4HeadB                              ;;No light at the camera
    m2z [xsi].Item.r4HeadG
    m2z [xsi].Item.r4HeadR
    m2m [xsi].Item.r4Layer2, $CReal4(1.0e-6), eax       ;;The landscape stores heights and materials there
    m2z [xsi].Item.r4HazeEnd
    m2z [xsi].Item.dBackColor
  endm
  OCall [xsi].Land::CanyonLand.Init, xsi
  OCall [xsi].Models::CanyonModels.Init, xsi
  OCall [xsi].Effects::CanyonEffects.Init, xsi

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
  .if ebx != TEX_COUNT || [xsi].Land.pMemory == NULL || [xsi].Models.pData == NULL || [xsi].Effects.pMasks == NULL || [xsi].Light.dReady == FALSE
    invoke MessageBox, 0, $OfsCStr("The textures and shapes can not be loaded."), offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod                                          ;No window: Run returns immediately
  .endif
  m2m [xsi].Models.pTexture, [xsi].Land.pTextures[TEX_HULL*sizeof(POINTER)], xax
  m2m [xsi].Models.pRock, [xsi].Land.pTextures[TEX_CLIFF*sizeof(POINTER)], xax

  OCall [xsi].Pad::XInputPad.Init, xsi, -1              ;The first controller. Works without one too
  OCall [xsi].Sound::SoundMixer.Init, xsi, offset SoundTable, SND_COUNT  ;Silent without an audio device
  OCall [xsi].Game::CanyonGame.Init, xsi, addr [xsi].Land, addr [xsi].Models, addr [xsi].Effects, addr [xsi].Sound
  mov [xsi].bReady, TRUE
  OCall xsi.ReadScores
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter

  ;Window. Caption and menus have the colors of Windows
  invoke NeoCaptionFollow
  mov [xsi].Game.bPilot, TRUE
  OCall [xsi].Game::CanyonGame.StartWorld, 0, TRUE      ;The first picture needs it
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szCanyonApp, offset szAppTitle, APPSTYLE, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CLIENT_WIDTH, CLIENT_HEIGHT, NULL, NULL, hInstance, pSelf
  OCall xsi.SetMenuCaption, TRUE
  OCall [xsi].Menu::NeoMenu.Init, xsi, [xsi].hWnd, 0, 0, NULL, NULL, 0
  invoke CheckMenuItem, [xsi].Menu.hMenu, IDM_SOUND, MF_BYCOMMAND or MF_CHECKED
  OCall xsi.ShowChecks
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT + NEO_CAPTION ;Now the DPI is known
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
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
  .if [xsi].dScreen != SCREEN_NAME
    mov [xsi].dPlayTick, $32($invoke(GetTickCount))
  .endif
  OCall xsi.UpdateMouse
  .if [xsi].bPause != FALSE
    m2z [xsi].r4Time
    OCall xsi.StopLoops
    OCall [xsi].Pad::XInputPad.StopRumble
  .else
    .if [xsi].Game.bPilot == FALSE
      OCall xsi.ReadKeys
    .endif
    OCall [xsi].Game::CanyonGame.Update, [xsi].r4Time
    OCall xsi.ShakePad
    OCall xsi.EndGame
  .endif
  OCall xsi.DrawPicture
  mov xbx, $invoke(GetDC, [xsi].hWnd)
  .if xbx != 0
    OCall xsi.ShowPicture, xbx
    invoke ReleaseDC, [xsi].hWnd, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.EndGame
; Purpose:    Next mission, end of the game or of the demonstration.
; Arguments:  None.
; Return:     Nothing.

Method Application.EndGame, uses xsi
  local dNext:DWORD

  SetObject xsi
  movss xmm0, [xsi].Game.r4State
  .if [xsi].Game.dState == STATE_WON
    comiss xmm0, $CReal4(6.0)                           ;Time to read the text [s]
    .if !CARRY?
      mov eax, [xsi].Game.dWorld
      inc eax
      mov dNext, eax
      OCall [xsi].Game::CanyonGame.StartWorld, dNext, FALSE
    .endif
  .elseif [xsi].Game.dState == STATE_VICTORY || [xsi].Game.dState == STATE_OVER
    comiss xmm0, $CReal4(8.0)
    .if !CARRY? || ([xsi].Game.dState == STATE_OVER && [xsi].Game.r4State > 40600000h)  ;3.5
      .if [xsi].dScreen != SCREEN_GAME
        OCall [xsi].Game::CanyonGame.StartWorld, [xsi].dWorld, TRUE  ;Background of the menu
      .else
        mov eax, [xsi].Scores.Entries[(SCORE_COUNT - 1)*sizeof(CANYONSCORE)].dScore
        .if [xsi].Game.dScore > eax && [xsi].Game.bPilot == FALSE
          mov [xsi].dScreen, SCREEN_NAME
          m2z [xsi].Game.r4State
          mov [xsi].Game.pSound, NULL
          OCall xsi.StopLoops
          OCall xsi.ReleaseKeys
        .else
          OCall xsi.ShowMenu
        .endif
      .endif
    .endif
  .endif
  ;As long as the name is written nothing starts again
  .if [xsi].dScreen == SCREEN_NAME
    m2z [xsi].Game.r4State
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
; Method:     Application.OnChar
; Purpose:    Event procedure for WM_CHAR message: name for the high scores.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnChar, uses xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_NAME
    lea xdi, [xsi].cPlayerName
    xor ecx, ecx
    .while CHR ptr [xdi + sizeof(CHR)*xcx] != 0
      inc ecx
    .endw
    mov eax, DWORD ptr wParam
    .if eax == VK_BACK
      .if ecx != 0
        mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], 0
      .endif
    .elseif eax >= 32 && eax != 127 && ecx < NAME_CHARS ;No control characters
      mov CHR ptr [xdi + sizeof(CHR)*xcx], ax
      mov CHR ptr [xdi + sizeof(CHR)*xcx + sizeof(CHR)], 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NameKey
; Purpose:    Write the name with the arrow keys or the game controller.
; Arguments:  Arg1: Virtual key code.
; Return:     Nothing.

Method Application.NameKey, uses xdi xsi, dKey:DWORD
  SetObject xsi
  lea xdi, [xsi].cPlayerName
  xor ecx, ecx
  .while CHR ptr [xdi + sizeof(CHR)*xcx] != 0
    inc ecx
  .endw
  .if dKey == VK_LEFT
    .if ecx != 0
      mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], 0
    .endif
  .elseif dKey == VK_RIGHT || ecx == 0                  ;New letter
    .if ecx < NAME_CHARS
      mov CHR ptr [xdi + sizeof(CHR)*xcx], "A"
      mov CHR ptr [xdi + sizeof(CHR)*xcx + sizeof(CHR)], 0
    .endif
  .else
    movzx eax, CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)]
    .if eax >= "a" && eax <= "z"
      sub eax, 32                                       ;Capital letter
    .endif
    .if dKey == VK_UP
      .if eax == "Z"
        mov eax, " "
      .elseif eax >= "A" && eax < "Z"
        inc eax
      .else
        mov eax, "A"
      .endif
    .else
      .if eax == "A"
        mov eax, " "
      .elseif eax > "A" && eax <= "Z"
        dec eax
      .else
        mov eax, "Z"
      .endif
    .endif
    mov CHR ptr [xdi + sizeof(CHR)*xcx - sizeof(CHR)], ax
  .endif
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
    .if [xsi].dScreen != SCREEN_NAME
      OCall xsi.StartGame
    .endif
    xor eax, eax

  .elseif ax == IDM_HELP_PAGE
    .if [xsi].dScreen != SCREEN_NAME
      OCall xsi.ToggleHelp
    .endif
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

  .elseif ax == IDM_SCORES
    .if [xsi].dScreen != SCREEN_NAME
      .if [xsi].dScreen == SCREEN_GAME
        OCall xsi.ShowMenu
      .endif
      mov [xsi].dNewRank, -1
      mov [xsi].bHelp, FALSE
      mov [xsi].dScreen, SCREEN_SCORES
    .endif
    xor eax, eax

  .elseif ax == IDM_PILOT
    .if [xsi].dScreen == SCREEN_GAME
      CheckOption Game.bPilot, IDM_PILOT
      invoke MemZero, addr [xsi].Game.Jet.bFire, 5*4    ;Release all inputs
    .endif
    xor eax, eax

  .elseif ax == IDM_INVERT
    CheckOption Scores.bInvert, IDM_INVERT
    invoke CanyonWriteFile, $OfsCStr("\Canyon3D_Scores.dat"), addr [xsi].Scores, sizeof(CANYONSCORES)
    xor eax, eax

  .elseif ax == IDM_SOUND
    CheckOption bSoundOn, IDM_SOUND
    OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
    xor eax, eax

  .elseif ax >= IDM_LEVEL && ax <= IDM_LEVEL_LAST
    .if [xsi].dScreen != SCREEN_NAME
      movzx eax, ax
      sub eax, IDM_LEVEL
      mov [xsi].Game.dLevel, eax
      OCall xsi.StartGame
    .endif
    xor eax, eax

  .elseif ax >= IDM_WORLD && ax <= IDM_WORLD_LAST
    .if [xsi].dScreen != SCREEN_NAME
      movzx eax, ax
      sub eax, IDM_WORLD
      mov [xsi].dWorld, eax
      OCall xsi.StartGame
    .endif
    xor eax, eax

  .elseif ax == IDM_INFO
    CheckOption bShowInfo, IDM_INFO
    xor eax, eax

  .elseif ax == IDM_FULL_SCREEN
    OCall xsi.ToggleFullScreen
    xor eax, eax

  .elseif ax == IDM_ABOUT
    OCall xsi.ReleaseKeys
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
      .if [xsi].bHelp != FALSE || [xsi].dScreen == SCREEN_SCORES
        mov ebx, VK_RETURN
      .elseif [xsi].dScreen == SCREEN_GAME && [xsi].bPause != FALSE
        mov ebx, VK_ESCAPE
      .endif
      .if ebx != "A"
        mov [xsi + "A"].$Obj(Application).bKeys, FALSE  ;It does not steer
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
  .if [xsi].dScreen == SCREEN_NAME
    .if ebx == VK_RETURN
      mov ecx, DWORD ptr lParam
      .if !(ecx & 40000000h)                            ;Not a repetition
        OCall xsi.StoreScore
        mov [xsi].dScreen, SCREEN_SCORES
        OCall [xsi].Game::CanyonGame.StartWorld, [xsi].dWorld, TRUE  ;Background
        mov [xsi].Game.bPilot, TRUE
      .endif
    .elseif ebx >= VK_LEFT && ebx <= VK_DOWN
      OCall xsi.NameKey, ebx
    .elseif ebx == VK_F11
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_FULL_SCREEN, 0
    .endif
    jmp @@Exit
  .endif
  .if [xsi].dScreen == SCREEN_SCORES
    .if ebx == VK_RETURN || ebx == VK_ESCAPE
      mov ecx, DWORD ptr lParam
      .if !(ecx & 40000000h)                            ;Not a repetition
        mov [xsi].dScreen, SCREEN_MENU
      .endif
      jmp @@Exit
    .endif
  .elseif [xsi].dScreen == SCREEN_MENU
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
        .elseif [xsi].dRow == ROW_SCORES
          invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_SCORES, 0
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
    .elseif eax == VK_F6
      mov ebx, IDM_PILOT
    .elseif eax == VK_F11
      mov ebx, IDM_FULL_SCREEN
    .elseif eax == VK_ESCAPE
      mov ebx, IDM_PAUSE
    .elseif eax == VK_RETURN
      .if [xsi].bPause != FALSE
        mov ebx, IDM_MENU
      .endif
    .elseif [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE && [xsi].Game.bPilot == FALSE
      .if eax == VK_CONTROL || eax == "E"
        mov [xsi].Game.Jet.bMissile, TRUE
      .elseif eax == "Q"
        mov [xsi].Game.Jet.sdRoll, -1
      .elseif eax == "R"
        mov [xsi].Game.Jet.sdRoll, 1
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
; Method:     Application.IsInPicture
; Purpose:    Find out if the mouse is below the caption and the menu bar.
; Arguments:  Arg1: lParam of a mouse message.
; Return:     eax = TRUE or FALSE.

Method Application.IsInPicture, uses xsi, lParam:LPARAM
  SetObject xsi
  movsx ecx, SWORD ptr lParam[2]
  mov edx, [xsi].dCaptionHeight
  add edx, [xsi].dBarHeight
  xor eax, eax
  .if SDWORD ptr ecx >= edx
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButton
; Purpose:    Event procedure for WM_LBUTTONDOWN message: menu and cannon.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.IsInPicture, lParam)) == FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  .if [xsi].bHelp != FALSE
    OCall xsi.ToggleHelp
  .elseif [xsi].dScreen == SCREEN_MENU
    OCall xsi.RowAt, lParam
    .if eax != -1
      mov [xsi].dRow, eax
      OCall xsi.PadKey, VK_RETURN                       ;The same as the key
    .endif
  .elseif [xsi].dScreen == SCREEN_SCORES
    OCall xsi.PadKey, VK_RETURN
  .elseif [xsi].dScreen == SCREEN_NAME
    invoke GetTickCount                                 ;The player may still be shooting
    sub eax, [xsi].dPlayTick
    .if eax > CLICK_WAIT
      OCall xsi.PadKey, VK_RETURN
    .endif
  .elseif [xsi].dScreen == SCREEN_GAME
    .if [xsi].bPause != FALSE
      OCall xsi.PadKey, VK_ESCAPE
    .elseif [xsi].Game.bPilot == FALSE
      invoke SetCapture, [xsi].hWnd                     ;The release comes to this window in any case
      mov [xsi].bTrigger, TRUE
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message: stop shooting.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bTrigger, FALSE
  .if $invoke(GetCapture) == [xsi].hWnd
    invoke ReleaseCapture
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message: select a line of the menu or steer.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.
; Note:       The message also comes without a movement, for example after a change of the window.

Method Application.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.IsInPicture, lParam)) == FALSE
    xor eax, eax
    ExitMethod
  .endif
  movsx eax, SWORD ptr lParam[0]
  movsx ecx, SWORD ptr lParam[2]
  sub ecx, [xsi].dCaptionHeight
  sub ecx, [xsi].dBarHeight                             ;Place in the picture
  xor ebx, ebx
  .if eax != [xsi].sdMouseX || ecx != [xsi].sdMouseY
    inc ebx
  .endif
  mov [xsi].sdMouseX, eax
  mov [xsi].sdMouseY, ecx
  .if ebx != FALSE
    .if [xsi].dScreen == SCREEN_MENU && [xsi].bHelp == FALSE
      OCall xsi.RowAt, lParam
      .if eax != -1
        mov [xsi].dRow, eax
      .endif
    .elseif [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE && [xsi].bMouse == FALSE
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
; Method:     Application.OnNeoCapColor
; Purpose:    Event procedure for WM_NEO_CAPCOLOR message. The menu in the caption asks for a color.
;             It can take the window for active while the caption is painted inactive (window of the
;             active thread, but not in the foreground): give it the colors of the caption.
; Arguments:  Arg1: NTC_CAPTION_xxx.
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
; Method:     Application.OnRButton
; Purpose:    Event procedure for WM_RBUTTONDOWN message: missile.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.IsInPicture, lParam)) == FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  .if [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE && [xsi].Game.bPilot == FALSE
    mov [xsi].Game.Jet.bMissile, TRUE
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
; Arguments:  Arg1: wParam, the new DPI.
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
    OCall xsi.OnEnterMenu, 0, 0                         ;The menu bar gets the keys, without WM_ENTERMENULOOP
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message: barrel roll.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dScreen == SCREEN_GAME && [xsi].bPause == FALSE && [xsi].Game.bPilot == FALSE
    mov ecx, 1                                          ;Up: to the right
    .if SWORD ptr wParam[2] < 0
      neg ecx
    .endif
    mov [xsi].Game.Jet.sdRoll, ecx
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
  MouseAxis sdMouseX, dSizeX, pX
  MouseAxis sdMouseY, dSizeY, pY
  xorps xmm0, OWORD ptr Mt16Sign                        ;Pixels count downwards
  movss REAL4 ptr [xax], xmm0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadKeys
; Purpose:    Set the inputs of the jet.
; Arguments:  None.
; Return:     Nothing.

KeyDown macro Key1:req, Key2:req
  xor eax, eax
  .if [xsi].bKeys[Key1] != FALSE || [xsi].bKeys[Key2] != FALSE
    inc eax
  .endif
endm

Method Application.ReadKeys, uses xbx xsi
  local r4X:REAL4, r4Y:REAL4

  SetObject xsi
  KeyDown VK_RIGHT, "D"
  mov ebx, eax
  KeyDown VK_LEFT, "A"
  sub ebx, eax
  cvtsi2ss xmm0, ebx
  movss r4X, xmm0
  KeyDown VK_UP, "W"
  mov ebx, eax
  KeyDown VK_DOWN, "S"
  sub ebx, eax
  cvtsi2ss xmm0, ebx
  movss r4Y, xmm0
  KeyDown VK_SPACE, VK_SPACE
  mov [xsi].Game.Jet.bFire, eax
  KeyDown VK_SHIFT, VK_SHIFT
  mov [xsi].Game.Jet.bBoost, eax
  KeyDown "X", "X"
  mov [xsi].Game.Jet.bBrake, eax
  .if [xsi].bTrigger != FALSE
    mov [xsi].Game.Jet.bFire, TRUE
  .endif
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
  .elseif [xsi].bMouse != FALSE
    OCall xsi.ReadMouse, addr r4X, addr r4Y
  .endif
  .if [xsi].bPad != FALSE                               ;Keyboard and controller work together
    mov ecx, [xsi].Pad.State.dButtons
    movss xmm0, r4X
    addss xmm0, [xsi].Pad.State.r4LX
    .if ecx & XINPUT_GAMEPAD_DPAD_RIGHT
      addss xmm0, r4MtOne
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_LEFT
      subss xmm0, r4MtOne
    .endif
    minss xmm0, r4MtOne
    maxss xmm0, r4MtMinusOne
    movss r4X, xmm0
    movss xmm0, r4Y
    addss xmm0, [xsi].Pad.State.r4LY
    .if ecx & XINPUT_GAMEPAD_DPAD_UP
      addss xmm0, r4MtOne
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_DOWN
      subss xmm0, r4MtOne
    .endif
    minss xmm0, r4MtOne
    maxss xmm0, r4MtMinusOne
    movss r4Y, xmm0
    movss xmm0, [xsi].Pad.State.r4RT
    comiss xmm0, $CReal4(0.25)
    .if !CARRY?
      mov [xsi].Game.Jet.bFire, TRUE
    .endif
    movss xmm0, [xsi].Pad.State.r4LT
    comiss xmm0, $CReal4(0.25)
    .if !CARRY?
      mov [xsi].Game.Jet.bBoost, TRUE
    .endif
    .if ecx & XINPUT_GAMEPAD_B
      mov [xsi].Game.Jet.bBrake, TRUE
    .endif
  .endif
  movss xmm0, r4Y
  .if [xsi].Scores.bInvert != FALSE
    xorps xmm0, OWORD ptr Mt16Sign
  .endif
  movss [xsi].Game.Jet.r4InY, xmm0
  m2m [xsi].Game.Jet.r4InX, r4X, eax
  movss xmm0, r4X                                       ;Time for the text at the start
  movss xmm1, r4Y
  mulss xmm0, xmm0
  mulss xmm1, xmm1
  addss xmm0, xmm1
  comiss xmm0, $CReal4(0.04)                            ;0.2^2
  .if !CARRY?
    movss xmm0, [xsi].r4Steered
    addss xmm0, [xsi].r4Time
    movss [xsi].r4Steered, xmm0
  .endif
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
  .elseif (dButton & XINPUT_GAMEPAD_BACK) && dScreenNow != SCREEN_NAME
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
    .elseif [xsi].Game.bPilot == FALSE
      .if dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_X)
        mov [xsi].Game.Jet.bMissile, TRUE
      .endif
      .if dButton & XINPUT_GAMEPAD_LEFT_SHOULDER
        mov [xsi].Game.Jet.sdRoll, -1
      .endif
      .if dButton & XINPUT_GAMEPAD_RIGHT_SHOULDER
        mov [xsi].Game.Jet.sdRoll, 1
      .endif
    .endif
  .endif
  .if ebx != 0
    OCall xsi.PadKey, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShakePad
; Purpose:    Vibration of the game controller after hits, explosions and supplies.
; Arguments:  None.
; Return:     Nothing.

PadRisen macro Item:req, Value:req, Heavy:req, Light:req ;;Not negative: compare like integers
  mov eax, [xsi].Value
  mov ecx, [xsi].r4Pad&Item
  mov [xsi].r4Pad&Item, eax
  .if eax > ecx && bShake != FALSE
    OCall [xsi].Pad::XInputPad.Rumble, $CReal4(Heavy), $CReal4(Light)
  .endif
endm

Method Application.ShakePad, uses xsi
  local bShake:DWORD

  SetObject xsi
  mov bShake, FALSE
  .if [xsi].bPad != FALSE && [xsi].dScreen == SCREEN_GAME && [xsi].Game.bPilot == FALSE
    mov bShake, TRUE
  .endif
  PadRisen Hit, Game.Jet.r4Hit, 0.8, 0.6
  PadRisen Shake, Game.r4Shake, 0.5, 0.3
  PadRisen Heal, Game.Jet.r4Heal, 0.0, 0.5
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadScores
; Purpose:    Read the high scores.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadScores, uses xsi
  SetObject xsi
  invoke CanyonReadFile, $OfsCStr("\Canyon3D_Scores.dat"), addr [xsi].Scores, sizeof(CANYONSCORES), SCORE_MAGIC
  .if eax != FILE_OK
    invoke MemZero, addr [xsi].Scores, sizeof(CANYONSCORES)
    mov [xsi].Scores.dMagic, SCORE_MAGIC
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StoreScore
; Purpose:    Add the score of the game to the high scores.
; Arguments:  None.
; Return:     Nothing.

Method Application.StoreScore, uses xbx xdi xsi
  SetObject xsi
  ;Place of the score
  lea xbx, [xsi].Scores.Entries
  xor edi, edi
  mov eax, [xsi].Game.dScore
  .while edi < SCORE_COUNT
    .break .if eax > [xbx].CANYONSCORE.dScore
    add xbx, sizeof CANYONSCORE
    inc edi
  .endw
  mov [xsi].dNewRank, edi
  .if edi < SCORE_COUNT
    ;Move the others down
    mov edi, (SCORE_COUNT - 1)*sizeof(CANYONSCORE)/4
    lea xcx, [xsi].Scores.Entries
    .while TRUE
      lea xax, [xcx + 4*xdi]
      .break .if xax <= xbx
      dec edi
      mov edx, DWORD ptr [xcx + 4*xdi]
      mov DWORD ptr [xax + sizeof(CANYONSCORE) - 4], edx
    .endw
    invoke MemZero, xbx, sizeof(CANYONSCORE)
    .if CHR ptr [xsi].cPlayerName == 0
      invoke StrCpy, addr [xsi].cPlayerName, $OfsCStr("Pilot")
    .endif
    invoke StrCpy, addr [xbx].CANYONSCORE.cName, addr [xsi].cPlayerName
    m2m [xbx].CANYONSCORE.dScore, [xsi].Game.dScore, eax
    m2m [xbx].CANYONSCORE.dWorld, [xsi].Game.dWorld, eax
    m2m [xbx].CANYONSCORE.dLevel, [xsi].Game.dLevel, eax
    invoke CanyonWriteFile, $OfsCStr("\Canyon3D_Scores.dat"), addr [xsi].Scores, sizeof(CANYONSCORES)
  .endif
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
  OCall [xsi].Pad::XInputPad.StopRumble
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RowAt
; Purpose:    Find the line of the menu at a place.
; Arguments:  Arg1: Place in the picture, like lParam of the mouse messages.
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
  sub ebx, [xsi].dCaptionHeight
  sub ebx, [xsi].dBarHeight                             ;Place in the picture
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
  local Rct:RECT

  SetObject xsi
  .if [xsi].Camera.pPixels != NULL
    OCall xsi.GetWorkRect, addr Rct                     ;The picture is below the caption
    invoke BitBlt, hDC, 0, Rct.top, [xsi].Camera.dSizeX, [xsi].Camera.dSizeY, [xsi].Camera.hDC, 0, 0, SRCCOPY
    invoke GdiFlush                                     ;The next picture is drawn without GDI
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChangeRow
; Purpose:    Change the value of the selected line of the menu.
; Arguments:  Arg1: -1 or 1.
; Return:     Nothing.

NextValue macro Value:req, Count:req                    ;;eax = next value
  mov eax, Value
  add eax, sdStep
  .if SDWORD ptr eax < 0
    mov eax, Count - 1
  .elseif eax == Count
    xor eax, eax
  .endif
endm

Method Application.ChangeRow, uses xsi, sdStep:SDWORD
  SetObject xsi
  .if [xsi].dRow == ROW_WORLD
    NextValue [xsi].dWorld, WORLD_COUNT
    mov [xsi].dWorld, eax
    OCall [xsi].Game::CanyonGame.StartWorld, [xsi].dWorld, TRUE  ;Shown in the background
    OCall xsi.ShowChecks
  .elseif [xsi].dRow == ROW_LEVEL
    NextValue [xsi].Game.dLevel, 3
    mov [xsi].Game.dLevel, eax
    OCall xsi.ShowChecks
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
; Method:     Application.ShowChecks
; Purpose:    Show the state in the menu bar.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowChecks, uses xbx xsi
  local dItem:DWORD

  SetObject xsi
  mov xbx, [xsi].Menu.hMenu
  mov eax, [xsi].Game.dLevel
  add eax, IDM_LEVEL
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_LEVEL, IDM_LEVEL_LAST, dItem, MF_BYCOMMAND
  mov eax, [xsi].dWorld
  add eax, IDM_WORLD
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_WORLD, IDM_WORLD_LAST, dItem, MF_BYCOMMAND
  mov eax, [xsi].bPause
  shl eax, 3                                            ;MF_CHECKED = 8
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_PAUSE, dItem
  mov eax, [xsi].Scores.bInvert
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_INVERT, dItem
  xor eax, eax
  .if [xsi].dScreen == SCREEN_GAME && [xsi].Game.bPilot != FALSE
    mov eax, MF_CHECKED
  .endif
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_PILOT, dItem
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowMenu
; Purpose:    Show the menu. The computer flies in the background.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowMenu, uses xsi
  SetObject xsi
  mov [xsi].dScreen, SCREEN_MENU
  mov [xsi].dRow, ROW_START
  mov [xsi].bHelp, FALSE
  mov [xsi].bHelpPause, FALSE
  mov [xsi].bPause, FALSE
  mov [xsi].Game.bPilot, TRUE
  mov [xsi].Game.pSound, NULL
  OCall xsi.StopLoops
  OCall [xsi].Game::CanyonGame.StartWorld, [xsi].dWorld, TRUE
  OCall xsi.ShowChecks
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartGame
; Purpose:    Start a new game in the chosen landscape.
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
  m2z [xsi].r4Steered
  mov [xsi].bPause, FALSE
  mov [xsi].Game.bPilot, FALSE
  lea xax, [xsi].Sound
  mov [xsi].Game.pSound, xax
  OCall [xsi].Game::CanyonGame.StartWorld, [xsi].dWorld, TRUE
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
  c2m WC.lpszClassName, offset szCanyonApp, xax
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
    .if [xsi].dScreen == SCREEN_GAME && [xsi].Game.bPilot == FALSE
      inc ebx
    .endif
  .endif
  .if ebx != [xsi].bMouseHeld
    mov [xsi].bMouseHeld, ebx
    .if ebx != FALSE
      OCall xsi.GetWorkRect, addr Rct                   ;Not over the caption
      invoke MapWindowPoints, [xsi].hWnd, HWND_DESKTOP, addr Rct, 2
      invoke ClipCursor, addr Rct
      invoke SetCursor, 0
    .else
      invoke ClipCursor, NULL
      invoke SetCursor, $invoke(LoadCursor, 0, IDC_ARROW)
    .endif
  .endif
MethodEnd
