; ==================================================================================================
; Title:      Pinball3D_Main.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    ObjAsm Pinball3D Application: window, inputs and texts.
; ==================================================================================================

CLSSTYLE            equ   0
APPSTYLE            equ   WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN
APPEXSTYLE          equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH        equ   1280                          ;Sizes in pixels at 96 DPI
CLIENT_HEIGHT       equ   720
MIN_WIDTH           equ   860
MIN_HEIGHT          equ   600
HUD_MARGIN          equ   18                            ;Distance of the texts to the edge [pixel], see dMargin

COLOR_TEXT          equ   $RGB(238, 250, 255)
COLOR_SOFT          equ   $RGB(185, 211, 230)
COLOR_ICE           equ   $RGB(125, 234, 255)
COLOR_SAND          equ   $RGB(255, 183, 101)
COLOR_LIME          equ   $RGB(200, 255, 90)

INPUT_LEFT          equ   0                             ;Buttons of the game
INPUT_RIGHT         equ   1
INPUT_LAUNCH        equ   2
INPUT_COUNT         equ   3

HELP_LINES          equ   9                             ;List of the keys

MENU_NONE           equ   0
MENU_TITLE          equ   1
MENU_PAUSE          equ   2
MENU_SCORES         equ   3                             ;Pages
MENU_NAME           equ   4
MENU_ITEMS          equ   6                             ;Lines of the title menu and of the pause menu

PUSH_PAUSE          equ   400                           ;Shortest time between two pushes with the wheel [ms]
ITEM_PLAY           equ   0
ITEM_GOON           equ   1
ITEM_NEW            equ   2
ITEM_VIEW           equ   3
ITEM_SOUND          equ   4
ITEM_RUMBLE         equ   5
ITEM_SCORES         equ   6
ITEM_QUIT           equ   7
ITEM_END            equ   8

CStr szPinballApp, "OAC_Pinball3D"

Object Application, ApplicationID, NeoApp               ;Window with the menu in its caption
  StaticMethod      ChangeName,   DWORD
  StaticMethod      CheckScore,   REAL4
  StaticMethod      ChooseView,   DWORD
  StaticMethod      CurrentMenu
  RedefineMethod    Done
  StaticMethod      DrawCentered, POINTER, HFONT, SDWORD, DWORD
  StaticMethod      DrawInfo
  StaticMethod      DrawKeys
  StaticMethod      DrawMenu,     DWORD
  StaticMethod      DrawMission
  StaticMethod      DrawName
  StaticMethod      DrawPicture
  StaticMethod      DrawScores
  StaticMethod      FindItem,     LPARAM
  StaticMethod      FreeButton
  StaticMethod      HasTextChanged
  StaticMethod      HoldButton,   POINTER, LPARAM
  RedefineMethod    Init
  StaticMethod      IsFrozen
  RedefineMethod    Layout
  StaticMethod      MakeFonts
  StaticMethod      MenuKey,      DWORD
  StaticMethod      NextPicture
  VirtualEvent      OnGetMinMaxInfo, WM_GETMINMAXINFO
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnActivate,   WPARAM, LPARAM
  RedefineMethod    OnDpiChanged, WPARAM, LPARAM
  RedefineMethod    OnNeoCapColor, WPARAM, LPARAM
  RedefineMethod    OnSysCommand, WPARAM, LPARAM
  StaticMethod      PadKey,       DWORD
  RedefineMethod    Paint,        PRECT
  StaticMethod      ReadInputs
  StaticMethod      ReadOptions
  StaticMethod      ReadPad
  StaticMethod      ReleaseKeys
  StaticMethod      ShowChecks
  StaticMethod      ShowPicture,  HDC
  StaticMethod      StartGame
  StaticMethod      Startup
  StaticMethod      StopRolling
  StaticMethod      StoreName
  StaticMethod      ToggleFullScreen
  StaticMethod      TurnLetter,   SDWORD
  StaticMethod      UseItem,      SDWORD
  StaticMethod      WriteOptions
  StaticMethod      WriteTexts

  VirtualEvent      OnChar,       WM_CHAR
  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnEnterMenu,  WM_ENTERMENULOOP
  VirtualEvent      OnEnterSize,  WM_ENTERSIZEMOVE
  VirtualEvent      OnExitSize,   WM_EXITSIZEMOVE
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButton,    WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,  WM_LBUTTONUP
  VirtualEvent      OnMButton,    WM_MBUTTONDOWN
  VirtualEvent      OnMButtonUp,  WM_MBUTTONUP
  VirtualEvent      OnMouseMove,  WM_MOUSEMOVE
  VirtualEvent      OnRButton,    WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,  WM_RBUTTONUP
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP
  VirtualEvent      OnWheel,      WM_MOUSEWHEEL

  Embed     Menu,   NeoMenu
  Embed     View,   PinView
  Embed     Sound,  SoundMixer
  Embed     Pad,    XInputPad                           ;Game controller
  Embed     Game,   PinGame
  Embed     Scores, PinScores

  DefineVariable    bReady,       DWORD,    FALSE       ;Everything is loaded
  DefineVariable    r4Time,       REAL4,    0.0         ;Time step of this picture [s]
  DefineVariable    qCounter,     QWORD,    0
  DefineVariable    qFrequency,   QWORD,    1
  DefineVariable    r4RenderMs,   REAL4,    0.0         ;Average time to draw a picture
  DefineVariable    r4StepMs,     REAL4,    16.0        ;Average time between pictures
  DefineVariable    bActive,      DWORD,    FALSE
  DefineVariable    bPause,       DWORD,    FALSE
  DefineVariable    bSizing,      DWORD,    FALSE       ;The user moves or resizes the window
  DefineVariable    bFullScreen,  DWORD,    FALSE
  DefineVariable    bShowInfo,    DWORD,    FALSE
  DefineVariable    dInfoWait,    DWORD,    0
  DefineVariable    bSoundOn,     DWORD,    TRUE        ;Stored in Pinball3D.ini
  DefineVariable    bRumble,      DWORD,    TRUE        ;The same: the controller may shake
  DefineVariable    dStartView,   DWORD,    VIEW_WHOLE  ;The same: view
  DefineVariable    bPad,         DWORD,    FALSE       ;A game controller is connected
  DefineVariable    bPadUsed,     DWORD,    FALSE       ;The controller was used after the last key or click
  DefineVariable    bPadText,     DWORD,    FALSE       ;The texts name the buttons of the controller
  DefineVariable    dPadStick,    DWORD,    0           ;PAD_xxx, directions of the left stick
  DefineVariable    bKeyA,        DWORD,    FALSE       ;The key A launches the ball: the text named the button A
  DefineVariable    bMouseL,      DWORD,    FALSE       ;Left mouse button: left flipper
  DefineVariable    bMouseR,      DWORD,    FALSE       ;Right mouse button: right flipper
  DefineVariable    bMouseM,      DWORD,    FALSE       ;Pressed wheel: launch the ball
  DefineVariable    dPushTick,    DWORD,    0           ;Last push with the wheel [ms]
  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    dMargin,      DWORD,    HUD_MARGIN  ;HUD_MARGIN in the DPI of the window
  DefineVariable    sdSide,       SDWORD,   300         ;Width of the free space beside the table
  DefineVariable    dPage,        DWORD,    MENU_NONE   ;MENU_SCORES or MENU_NAME, covers everything else
  DefineVariable    dChoice,      DWORD,    0           ;Selected line of the menu
  DefineVariable    dLastMenu,    DWORD,    MENU_NONE
  DefineVariable    ItemPlace,    RECT,     MENU_ITEMS dup({})  ;Lines of the menu in the window
  DefineVariable    dMouse,       DWORD,    -1          ;Last place of the mouse
  DefineVariable    r4Tour,       REAL4,    0.0         ;Movement of the lower view while nobody plays, 0..2
  DefineVariable    r4Repeat,     REAL4,    0.0         ;Time until a held stick acts again
  DefineVariable    bScoreDone,   DWORD,    TRUE        ;The score of the last game was compared with the list
  DefineVariable    r4OverTime,   REAL4,    0.0         ;Time since the end of the game or since the page is shown
  DefineVariable    dPlace,       DWORD,    SCORE_COUNT ;Place of the last score in the list
  DefineVariable    cName,        CHR,      NAME_LENGTH + 4 dup(0)
  DefineVariable    bNewName,     DWORD,    FALSE       ;The name was not edited yet
  DefineVariable    dNameChange,  DWORD,    0           ;Counts the changes of the name
  DefineVariable    dShown,       DWORD,    32 dup(-1)  ;Values in the texts of the last picture
  DefineVariable    hTextFont,    HFONT,    0
  DefineVariable    hMenuFont,    HFONT,    0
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

CStr szKey00,      "Left flipper"
CStr szKey01,      "Left arrow, A, left button"
CStr szKey02,      "LB"
CStr szKey10,      "Right flipper"
CStr szKey11,      "Right arrow, L, right button"
CStr szKey12,      "RB"
CStr szKey20,      "Launch the ball"
CStr szKey21,      "hold Space or wheel, let go"
CStr szKey22,      "hold button A, let go"
CStr szKey30,      "Push the table"
CStr szKey31,      "Q, Up arrow, P, turn wheel"
CStr szKey32,      "left stick"
CStr szKey40,      "Pause"
CStr szKey41,      "Esc"
CStr szKey42,      "Start"
CStr szKey50,      "New game"
CStr szKey51,      "F2"
CStr szKey52,      "Start, menu"
CStr szKey80,      "Change the view"
CStr szKey81,      "C"
CStr szKey82,      "Y"
CStr szKey60,      "Sound"
CStr szKey61,      "F4"
CStr szKey70,      "Full screen"
CStr szKey71,      "F11"
align @WordSize
LaneLetters       CHR       "I", 0, "C", 0, "E", 0         ;Three texts
align @WordSize
KeyTable          POINTER   offset szKey00, offset szKey01, offset szKey02
                  POINTER   offset szKey10, offset szKey11, offset szKey12
                  POINTER   offset szKey20, offset szKey21, offset szKey22
                  POINTER   offset szKey30, offset szKey31, offset szKey32
                  POINTER   offset szKey40, offset szKey41, offset szKey42
                  POINTER   offset szKey80, offset szKey81, offset szKey82
                  POINTER   offset szKey50, offset szKey51, offset szKey52
                  POINTER   offset szKey60, offset szKey61, offset szKey61
                  POINTER   offset szKey70, offset szKey71, offset szKey71

.code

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
  or dFormat, DT_NOPREFIX
  invoke SetTextColor, hDC, $RGB(0, 0, 0)
  invoke DrawText, hDC, pText, -1, addr Rct, dFormat
  invoke SetTextColor, hDC, dColor
  invoke DrawText, hDC, pText, -1, pRect, dFormat
  ret
WriteShadowText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ScoreText
; Purpose:    Write a number with a comma after each group of three digits.
; Arguments:  Arg1: -> Buffer, 16 characters.
;             Arg2: Number.
; Return:     Nothing.

ScoreText proc uses xbx xdi xsi, pBuffer:POINTER, dValue:DWORD
  local cDigits[16]:CHR

  invoke wsprintf, addr cDigits, $OfsCStr("%u"), dValue
  mov ebx, eax                                          ;Number of digits
  mov xdi, pBuffer
  lea xsi, cDigits
  .while ebx != 0
    movzx eax, CHR ptr [xsi]
    if sizeof(CHR) eq 2
      mov [xdi], ax
    else
      mov [xdi], al
    endif
    add xsi, sizeof CHR
    add xdi, sizeof CHR
    dec ebx
    .if ebx == 3 || ebx == 6 || ebx == 9
      mov CHR ptr [xdi], ','
      add xdi, sizeof CHR
    .endif
  .endw
  mov CHR ptr [xdi], 0
  ret
ScoreText endp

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
; Purpose:    Adapt a distance to the size of the texts.
; Arguments:  Arg1: Distance at a picture height of 720 pixels.
; Return:     eax = distance.

Scaled macro Value:req
  imul eax, [xsi].dUnit, Value
  shr eax, 4
endm

; --------------------------------------------------------------------------------------------------
; Macros:     LeftSide, RightSide
; Purpose:    Set the rectangle of a text to the free space beside the table.
; Arguments:  Arg1: Upper edge, at a picture height of 720 pixels.
; Return:     Nothing.

LeftSide macro Top_:req
  m2m Rct.left, [xsi].dMargin, eax
  m2m Rct.right, [xsi].sdSide, eax
  m2m Rct.bottom, [xsi].View.dWinY, eax
  Scaled Top_
  mov Rct.top, eax
endm

RightSide macro Top_:req
  LeftSide Top_
  mov eax, [xsi].View.dWinX
  sub eax, [xsi].sdSide
  mov Rct.left, eax
  mov eax, [xsi].View.dWinX
  sub eax, [xsi].dMargin
  mov Rct.right, eax
endm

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
  for Item, <hTextFont, hMenuFont, hBigFont, hHugeFont>
    .if [xsi].Item != 0
      invoke DeleteObject, [xsi].Item
    .endif
  endm
  .if [xsi].bReady != FALSE
    .if [xsi].dPage == MENU_NAME
      OCall xsi.StoreName                               ;Do not lose the score
    .endif
    OCall [xsi].Scores::PinScores.Done
    OCall [xsi].Pad::XInputPad.Done
    OCall [xsi].Sound::SoundMixer.Done
    OCall [xsi].Game::PinGame.Done
    mov [xsi].Menu.dClientBar, TRUE                     ;FALSE in full screen. Done destroys the menu only with TRUE
    OCall [xsi].Menu::NeoMenu.Done
  .endif
  OCall [xsi].View::PinView.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawKeys
; Purpose:    Write the list of the keys at the right side.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawKeys, uses xbx xdi xsi
  local Rct:RECT, pText:POINTER, dLine:DWORD

  SetObject xsi
  mov xbx, [xsi].View.hShow
  lea xdi, KeyTable
  RightSide 22
  mov dLine, 0
  .while dLine < HELP_LINES
    invoke SelectObject, xbx, [xsi].hTextFont
    m2m pText, [xdi], xax
    invoke WriteShadowText, xbx, pText, addr Rct, DT_RIGHT or DT_TOP or DT_SINGLELINE, COLOR_SOFT
    Scaled 19
    add Rct.top, eax
    mov eax, [xsi].bPadText
    .if eax != FALSE
      mov eax, sizeof POINTER
    .endif
    m2m pText, [xdi + xax + sizeof POINTER], xcx
    invoke WriteShadowText, xbx, pText, addr Rct, DT_RIGHT or DT_TOP or DT_SINGLELINE, COLOR_TEXT
    Scaled 27
    add Rct.top, eax
    add xdi, 3*sizeof POINTER
    inc dLine
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMission
; Purpose:    Write the mission, its progress and its time at the left side.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawMission, uses xbx xdi xsi
  local cText[64]:CHR, Rct:RECT, Bar:RECT, pText:POINTER, dColor:DWORD, dMinutes:DWORD, dSeconds:DWORD, hBrush:HBRUSH

  SetObject xsi
  mov xbx, [xsi].View.hShow
  imul eax, [xsi].Game.dMission, sizeof PINMISSION
  lea xdi, MissionTable
  add xdi, xax
  LeftSide 254
  invoke SelectObject, xbx, [xsi].hTextFont
  c2m pText, $OfsCStr("Next mission"), xax
  .if [xsi].Game.bMission != FALSE
    c2m pText, $OfsCStr("Mission"), xax
  .endif
  invoke WriteShadowText, xbx, pText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_SOFT
  LeftSide 271
  invoke SelectObject, xbx, [xsi].hBigFont
  m2m pText, [xdi].PINMISSION.pName, xax
  invoke WriteShadowText, xbx, pText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_TEXT
  LeftSide 312
  invoke SelectObject, xbx, [xsi].hTextFont
  m2m pText, [xdi].PINMISSION.pText, xax
  .if [xsi].Game.bCatch != FALSE
    c2m pText, offset szDoCatch, xax
  .endif
  .if [xsi].Game.bMission == FALSE
    c2m pText, $OfsCStr("Starts when the ball is in the dock"), xax
    .if [xsi].Game.dMission == MISSION_ICE && [xsi].Game.dRank == 0 && [xsi].Game.dRing == 0
      c2m pText, $OfsCStr("Starts with the ball"), xax
    .endif
  .endif
  invoke WriteShadowText, xbx, pText, addr Rct, DT_LEFT or DT_TOP or DT_WORDBREAK, COLOR_TEXT

  .if [xsi].Game.bMission != FALSE
    LeftSide 356
    invoke wsprintf, addr cText, $OfsCStr("%u of %u"), [xsi].Game.dDone, [xsi].Game.dGoal
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_TEXT
    ;Bar
    LeftSide 382
    s2s Bar, Rct, xmm0, xmm1, xax, xcx
    Scaled 200
    add eax, Bar.left
    mov Bar.right, eax
    Scaled 7
    add eax, Bar.top
    mov Bar.bottom, eax
    mov hBrush, $invoke(CreateSolidBrush, $RGB(45, 62, 92))
    invoke FillRect, xbx, addr Bar, hBrush
    invoke DeleteObject, hBrush
    Scaled 200
    imul eax, [xsi].Game.dDone
    xor edx, edx
    mov ecx, [xsi].Game.dGoal
    .if ecx != 0
      div ecx
    .endif
    add eax, Bar.left
    mov Bar.right, eax
    mov hBrush, $invoke(CreateSolidBrush, COLOR_ICE)
    invoke FillRect, xbx, addr Bar, hBrush
    invoke DeleteObject, hBrush
    .if [xsi].Game.r4Limit != 0
      LeftSide 398
      cvttss2si eax, [xsi].Game.r4Limit
      xor edx, edx
      mov ecx, 60                                       ;Seconds per minute
      div ecx
      mov dSeconds, edx
      mov dMinutes, eax
      invoke wsprintf, addr cText, $OfsCStr("Time %u:%02u"), dMinutes, dSeconds
      mov dColor, COLOR_ICE
      ;If Game.r4Limit < 10
      movss xmm0, [xsi].Game.r4Limit
      comiss xmm0, $CReal4(10.0)
      .if CARRY?
        mov dColor, COLOR_SAND
      .endif
      invoke SelectObject, xbx, [xsi].hBigFont
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, dColor
    .endif
  .endif

  .if [xsi].Game.r4Bonus != 0
    LeftSide 398
    .if [xsi].Game.r4Limit != 0
      LeftSide 430                                      ;Below the time of the mission
    .endif
    cvttss2si eax, [xsi].Game.r4Bonus
    invoke wsprintf, addr cText, $OfsCStr("Bonus round 0:%02u"), eax
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_LIME
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.HasTextChanged
; Purpose:    Compare everything that the texts show with the last picture.
; Arguments:  None.
; Return:     eax = TRUE if the texts have to be written again.

CompareText macro Index:req, Value:req
  mov eax, Value
  .if eax != [xsi].dShown[4*Index]
    mov [xsi].dShown[4*Index], eax
    inc ecx
  .endif
endm

Method Application.HasTextChanged, uses xsi
  SetObject xsi
  xor ecx, ecx
  CompareText 0, [xsi].Game.dScore
  CompareText 1, [xsi].Game.dBall
  CompareText 2, [xsi].Game.dMultiplier
  CompareText 3, [xsi].Game.dState
  CompareText 4, [xsi].bPadText
  CompareText 5, [xsi].bPause
  mov eax, DWORD ptr [xsi].Game.pMessage
  .if [xsi].Game.r4Message == 0
    xor eax, eax
  .endif
  CompareText 6, eax
  CompareText 7, [xsi].bShowInfo
  mov eax, [xsi].Game.bLane[0]
  lea eax, [2*eax]
  or eax, [xsi].Game.bLane[4]
  lea eax, [2*eax]
  or eax, [xsi].Game.bLane[8]
  CompareText 8, eax
  CompareText 9, [xsi].Game.dMission
  CompareText 10, [xsi].Game.bMission
  CompareText 11, [xsi].Game.dDone
  CompareText 12, [xsi].Game.dRank
  CompareText 13, [xsi].Game.dRing
  cvttss2si eax, [xsi].Game.r4Limit                     ;Seconds
  CompareText 14, eax
  cvttss2si eax, [xsi].Game.r4Bonus
  .if [xsi].Game.r4Bonus != 0
    inc eax
  .endif
  CompareText 15, eax
  CompareText 16, [xsi].Game.dGoal
  CompareText 17, [xsi].Game.bCatch
  CompareText 18, [xsi].View.dView
  CompareText 19, [xsi].dPage
  CompareText 20, [xsi].dChoice
  CompareText 21, [xsi].bSoundOn
  CompareText 22, [xsi].bRumble
  CompareText 23, [xsi].dNameChange
  xor eax, eax
  .if ecx != 0
    inc eax
  .elseif [xsi].bShowInfo != FALSE
    inc [xsi].dInfoWait
    .if [xsi].dInfoWait >= 30                           ;Pictures between two texts with the speed
      mov [xsi].dInfoWait, eax
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawInfo
; Purpose:    Write the texts of the picture with GDI.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawInfo, uses xbx xdi xsi
  local cText[256]:CHR, Rct:RECT, dFps:DWORD, dMs10:DWORD, dTenth:DWORD, pHint:POINTER, dColor:DWORD

  SetObject xsi
  mov xbx, [xsi].View.hShow
  invoke SetBkMode, xbx, TRANSPARENT

  .if [xsi].dPage != MENU_NONE
    .if [xsi].dPage == MENU_NAME
      OCall xsi.DrawName
    .else
      OCall xsi.DrawScores
    .endif
    invoke GdiFlush
    ExitMethod
  .endif
  .if [xsi].bPause != FALSE
    OCall xsi.DrawCentered, $OfsCStr("Pause"), [xsi].hHugeFont, -170, COLOR_SAND
    OCall xsi.DrawMenu, MENU_PAUSE
    SelectHint pHint, "Up, Down, Enter    Esc: go on", "Stick, button A    B: go on"
    OCall xsi.DrawCentered, pHint, [xsi].hMenuFont, 125, COLOR_SAND
  .endif

  ;Left side
  .if [xsi].Game.dState == STATE_DEMO
    LeftSide 14
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, $OfsCStr("Comet", 13, 10, "Harbour"), addr Rct, DT_LEFT or DT_TOP, COLOR_SAND
    OCall xsi.DrawMenu, MENU_TITLE
    .if [xsi].Scores.Entries.dScore != 0
      LeftSide 340
      invoke SelectObject, xbx, [xsi].hTextFont
      invoke WriteShadowText, xbx, $OfsCStr("High score"), addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_SOFT
      LeftSide 357
      invoke ScoreText, addr cText, [xsi].Scores.Entries.dScore
      invoke SelectObject, xbx, [xsi].hBigFont
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_TEXT
    .endif
  .else
    LeftSide 14
    invoke SelectObject, xbx, [xsi].hTextFont
    invoke WriteShadowText, xbx, $OfsCStr("Score"), addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_SOFT
    LeftSide 30
    invoke ScoreText, addr cText, [xsi].Game.dScore
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_TEXT

    LeftSide 100
    invoke SelectObject, xbx, [xsi].hTextFont
    invoke WriteShadowText, xbx, $OfsCStr("Rank"), addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_SOFT
    LeftSide 117
    mov eax, [xsi].Game.dRank
    lea xcx, RankNames
    m2m pHint, [xcx + sizeof(POINTER)*xax], xdx
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_SAND

    LeftSide 164
    invoke wsprintf, addr cText, $OfsCStr("Ball %u of 3"), [xsi].Game.dBall
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_ICE
    ;Lanes that the ball has passed. The bumpers hide their lamps
    LeftSide 202
    xor edi, edi
    .while edi < 3
      mov dColor, $RGB(70, 95, 125)
      .if [xsi + 4*xdi].$Obj(Application).Game.bLane != FALSE
        mov dColor, COLOR_ICE
      .endif
      lea xax, LaneLetters
      lea xax, [xax + 2*sizeof(CHR)*xdi]
      mov pHint, xax
      invoke WriteShadowText, xbx, pHint, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, dColor
      Scaled 30
      add Rct.left, eax
      inc edi
    .endw
    .if [xsi].Game.dMultiplier > 1
      invoke wsprintf, addr cText, $OfsCStr("x %u"), [xsi].Game.dMultiplier
      Scaled 14
      add Rct.left, eax
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP or DT_SINGLELINE, COLOR_LIME
    .endif
    OCall xsi.DrawMission
    invoke SelectObject, xbx, [xsi].hBigFont
    LeftSide 462
    .if [xsi].Game.dState == STATE_OVER
      invoke WriteShadowText, xbx, $OfsCStr("Game over"), addr Rct, DT_LEFT or DT_TOP or DT_WORDBREAK, COLOR_TEXT
    .elseif [xsi].Game.r4Message != 0
      invoke WriteShadowText, xbx, [xsi].Game.pMessage, addr Rct, DT_LEFT or DT_TOP or DT_WORDBREAK, COLOR_LIME
    .endif
  .endif

  ;Right side
  .if [xsi].bPause == FALSE
    OCall xsi.DrawKeys
    c2m pHint, NULL, xax
    .if [xsi].Game.dState == STATE_DEMO
      SelectHint pHint, "Up, Down, Enter", "Stick, button A"
    .elseif [xsi].Game.dState == STATE_OVER
      SelectHint pHint, <"Enter or click: play", 13, 10, "Esc: menu">, <"Button A: play", 13, 10, "Button B: menu">
    .elseif [xsi].Game.dState == STATE_LAUNCH
      SelectHint pHint, "Hold Space or the wheel, then let go", "Hold button A, then let go"
    .endif
    .if pHint != NULL
      RightSide 462
      invoke SelectObject, xbx, [xsi].hBigFont
      invoke WriteShadowText, xbx, pHint, addr Rct, DT_RIGHT or DT_TOP or DT_WORDBREAK, COLOR_SAND
    .endif
  .endif

  .if [xsi].bShowInfo != FALSE
    invoke SelectObject, xbx, [xsi].hTextFont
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
    LeftSide 0
    mov eax, [xsi].View.dWinY
    mov Rct.top, eax
    Scaled 60
    sub Rct.top, eax
    invoke wsprintf, addr cText, $OfsCStr("%u fps", 13, 10, "%u.%u ms, %u x %u"), dFps, dMs10, dTenth, [xsi].View.dWinX, [xsi].View.dWinY
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, COLOR_TEXT
  .endif
  invoke GdiFlush                                       ;The next picture is drawn without GDI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WriteTexts
; Purpose:    Write all texts. None of the fonts is in use after that.
; Arguments:  None.
; Return:     Nothing.

Method Application.WriteTexts, uses xsi
  SetObject xsi
  OCall xsi.DrawInfo
  invoke SelectObject, [xsi].View.hShow, $invoke(GetStockObject, SYSTEM_FONT)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPicture
; Purpose:    Draw the table, the balls and the texts.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPicture, uses xbx xdi xsi
  local qBegin:QWORD, qEnd:QWORD, bText:DWORD, bWait:DWORD, r4Item:REAL4, dValue:DWORD

  SetObject xsi
  .if [xsi].View.pPixels == NULL
    ExitMethod
  .endif
  invoke QueryPerformanceCounter, addr qBegin

  ;Lamps: 32 steps, so slow changes do not cost time in each picture
  xor ebx, ebx
  .while ebx < LAMP_COUNT
    ;r4Item = $Obj(Application).Game.r4Lamp*32
    movss xmm0, [xsi + 4*xbx].$Obj(Application).Game.r4Lamp
    mulss xmm0, $CReal4(32.0)
    movss r4Item, xmm0
    cvtss2si eax, r4Item
    shl eax, 3
    mov dValue, eax
    OCall [xsi].View::PinView.SetLamp, ebx, dValue
    inc ebx
  .endw
  ;Flippers: 12 pictures after the first one, plunger: 8, side kickers: 1
  xor ebx, ebx
  .while ebx < 2
    ;r4Item = ($Obj(Application).Game.Table.r4Flip - r4FlipRest)/(r4FlipUp - r4FlipRest)*12
    movss xmm0, [xsi + 4*xbx].$Obj(Application).Game.Table.r4Flip
    subss xmm0, r4FlipRest
    movss xmm1, r4FlipUp
    subss xmm1, r4FlipRest
    divss xmm0, xmm1
    mulss xmm0, $CReal4(12.0)
    movss r4Item, xmm0
    cvtss2si eax, r4Item
    mov dValue, eax
    lea edi, [xbx + PART_FLIP_L]
    OCall [xsi].View::PinView.SetPart, edi, dValue
    mov dValue, 0
    ;If $Obj(Application).Game.Table.r4KickWait[12] > 0.03
    movss xmm0, $CReal4(0.03)
    comiss xmm0, [xsi + 4*xbx].$Obj(Application).Game.Table.r4KickWait[12]
    .if CARRY?
      mov dValue, 1
    .endif
    lea edi, [xbx + PART_SLING_L]
    OCall [xsi].View::PinView.SetPart, edi, dValue
    inc ebx
  .endw
  ;r4Item = Game.Table.r4Pull*8
  movss xmm0, [xsi].Game.Table.r4Pull
  mulss xmm0, $CReal4(8.0)
  movss r4Item, xmm0
  cvtss2si eax, r4Item
  mov dValue, eax
  OCall [xsi].View::PinView.SetPart, PART_PLUNGER, dValue
  ;Spinner: half a turn has RADAR_FRAMES pictures, the first one is in the table
  ;r4Item = Game.r4Radar*3.8197186  (12/pi)
  movss xmm0, [xsi].Game.r4Radar
  mulss xmm0, $CReal4(3.8197186)
  movss r4Item, xmm0
  cvttss2si eax, r4Item
  .if eax >= RADAR_FRAMES
    xor eax, eax
  .endif
  mov dValue, eax
  OCall [xsi].View::PinView.SetPart, PART_RADAR, dValue
  ;Containers: one digit with the base CARGO_STEPS for each
  mov ebx, 2
  mov dValue, 0
  .while SDWORD ptr ebx >= 0
    ;r4Item = $Obj(Application).Game.Table.r4Down*2
    movss xmm0, [xsi + 4*xbx].$Obj(Application).Game.Table.r4Down
    mulss xmm0, $CReal4(2.0)
    movss r4Item, xmm0
    cvtss2si eax, r4Item
    imul ecx, dValue, CARGO_STEPS
    add eax, ecx
    mov dValue, eax
    dec ebx
  .endw
  OCall [xsi].View::PinView.SetPart, PART_CARGO, dValue

  mov bText, $32($OCall(xsi.HasTextChanged))
  mov eax, [xsi].View.bAll
  or bText, eax
  mov bWait, $32($OCall(xsi.IsFrozen))
  .if eax == FALSE || bText != FALSE                    ;Nothing moves during the pause
    OCall [xsi].View::PinView.DrawChanges
    OCall [xsi].View::PinView.DrawBalls, addr [xsi].Game.Table
    mov [xsi].View.bText, FALSE
    .if bWait == FALSE
      .if bText != FALSE
        OCall [xsi].View::PinView.BeginText, 0
        OCall xsi.WriteTexts
        OCall [xsi].View::PinView.BeginText, 1
        OCall xsi.WriteTexts
        OCall [xsi].View::PinView.EndText
        mov bText, FALSE
      .endif
      mov [xsi].View.bText, TRUE
    .endif
    OCall [xsi].View::PinView.ShowPart
    .if bWait != FALSE
      OCall [xsi].View::PinView.Darken
    .endif
    .if bText != FALSE
      OCall xsi.WriteTexts
    .endif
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
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the SDI application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xsi
  SetObject xsi
  ACall xsi.Init
  OCall [xsi].View::PinView.Init, xsi
  .if [xsi].View.bReady == FALSE
    invoke MessageBox, 0, $OfsCStr("The pictures can not be loaded."), offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod                                          ;No window: Run returns immediately
  .endif
  OCall [xsi].Pad::XInputPad.Init, xsi, -1              ;The first controller. Works without one too
  OCall [xsi].Sound::SoundMixer.Init, xsi, offset SoundTable, SND_COUNT  ;Silent without an audio device
  OCall [xsi].Game::PinGame.Init, xsi, addr [xsi].Sound
  OCall [xsi].Scores::PinScores.Init, xsi
  mov [xsi].bReady, TRUE
  OCall xsi.ReadOptions
  OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
  .if [xsi].dStartView != VIEW_WHOLE
    OCall [xsi].View::PinView.SetView, [xsi].dStartView ;If this fails the first one is still there
  .endif
  OCall [xsi].View::PinView.StartLoading
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter

  ;Window
  invoke NeoCaptionFollow                               ;Caption and menus in the colors of Windows
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szPinballApp, offset szAppTitle, APPSTYLE, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CLIENT_WIDTH, CLIENT_HEIGHT, NULL, NULL, hInstance, pSelf
  OCall xsi.SetMenuCaption, TRUE
  OCall [xsi].Menu::NeoMenu.Init, xsi, [xsi].hWnd, 0, 0, NULL, NULL, 0
  OCall xsi.ShowChecks
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT + NEO_CAPTION ;Now the DPI is known
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MakeFonts
; Purpose:    Create the fonts for the size of the free space beside the table.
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

Method Application.MakeFonts, uses xbx xsi
  local sdHeight:SDWORD

  SetObject xsi
  invoke DpiGetForWindow, [xsi].hWnd
  mov [xsi].dMargin, $32($invoke(DpiScale, HUD_MARGIN, eax))
  cvttss2si eax, [xsi].View.r4Free
  mov [xsi].sdSide, eax
  ;The texts need a height of 600 and a width of 240 at the unit 16
  sub eax, [xsi].dMargin
  shl eax, 4
  xor edx, edx
  mov ecx, 240
  div ecx
  mov ebx, eax
  mov eax, [xsi].View.dWinY
  shl eax, 4
  xor edx, edx
  mov ecx, 600
  div ecx
  .if eax > ebx
    mov eax, ebx
  .endif
  .if eax < 8
    mov eax, 8
  .endif
  .if eax != [xsi].dUnit || [xsi].hTextFont == 0
    mov [xsi].dUnit, eax
    MakeFont hTextFont, 16
    MakeFont hMenuFont, 22
    MakeFont hBigFont, 30
    MakeFont hHugeFont, 50
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextPicture
; Purpose:    Advance the game, draw a picture and show it.
; Arguments:  None.
; Return:     Nothing.

Method Application.NextPicture, uses xbx xsi
  local qNow:QWORD, r4Rest:REAL4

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
    ;Any button or stick. ReadPad sends keys, so this comes after it
    mov eax, [xsi].Pad.State.dButtons
    or eax, [xsi].Pad.State.r4LX
    or eax, [xsi].Pad.State.r4LY
    or eax, [xsi].Pad.State.r4RX
    or eax, [xsi].Pad.State.r4RY
    or eax, [xsi].Pad.State.r4LT
    or eax, [xsi].Pad.State.r4RT
    add eax, eax                                        ;Without the sign: -0.0 is no movement
    .if eax != 0
      mov [xsi].bPadUsed, TRUE
    .endif
  .endif
  mov eax, [xsi].bPad
  and eax, [xsi].bPadUsed
  mov [xsi].bPadText, eax
  OCall xsi.CheckScore, [xsi].r4Time
  OCall xsi.CurrentMenu
  .if eax != [xsi].dLastMenu
    mov [xsi].dLastMenu, eax
    mov [xsi].dChoice, 0
  .endif
  OCall xsi.IsFrozen
  .if eax != FALSE
    OCall xsi.StopRolling
  .else
    OCall xsi.ReadInputs
    OCall [xsi].Game::PinGame.Update, [xsi].r4Time
    .if [xsi].bRumble != FALSE && [xsi].bPadText != FALSE
      OCall [xsi].Pad::XInputPad.Rumble, [xsi].Game.r4Shock, [xsi].Game.r4Buzz
    .endif
    m2z [xsi].Game.r4Shock
    m2z [xsi].Game.r4Buzz
    m2m r4Rest, $CReal4(1.0), eax                       ;The flippers and the plunger
    .if [xsi].Game.dState == STATE_DEMO
      ;r4Tour = r4Tour + r4Time*0.05  (The title shows the whole table slowly)
      movss xmm0, [xsi].r4Time
      mulss xmm0, $CReal4(0.05)
      addss xmm0, [xsi].r4Tour
      movss [xsi].r4Tour, xmm0
      ;If r4Tour > 2
      movss xmm0, $CReal4(2.0)
      comiss xmm0, [xsi].r4Tour
      .if CARRY?
        m2z [xsi].r4Tour
      .endif
      ;r4Rest = abs(r4Tour - 1)
      movss xmm0, [xsi].r4Tour
      subss xmm0, $CReal4(1.0)
      andps xmm0, OWORD ptr Mt16Abs
      movss r4Rest, xmm0
      ;r4Rest = r4Rest*r4Rest*(3 - 2*r4Rest)
      movss xmm0, $CReal4(3.0)
      movss xmm1, $CReal4(2.0)
      mulss xmm1, r4Rest
      subss xmm0, xmm1
      movss xmm1, r4Rest
      mulss xmm1, r4Rest
      mulss xmm0, xmm1
      movss r4Rest, xmm0
    .endif
    OCall [xsi].View::PinView.Follow, addr [xsi].Game.Table, [xsi].r4Time, r4Rest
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
  .endif
  ACall xsi.OnActivate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(NeoAbout), hIcon:HICON

  SetObject xsi
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
    xor eax, eax

  .elseif ax == IDM_RESTART
    OCall xsi.StartGame
    xor eax, eax

  .elseif ax == IDM_PAUSE
    mov ecx, [xsi].Game.dState
    .if [xsi].dPage == MENU_NONE && ecx != STATE_DEMO && ecx != STATE_OVER
      xor [xsi].bPause, TRUE
      OCall xsi.ShowChecks
    .endif
    xor eax, eax

  .elseif ax == IDM_SOUND
    xor [xsi].bSoundOn, TRUE
    OCall xsi.ShowChecks
    OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax == IDM_RUMBLE
    xor [xsi].bRumble, TRUE
    .if [xsi].bRumble != FALSE && [xsi].bPadText != FALSE
      OCall [xsi].Pad::XInputPad.Rumble, $CReal4(0.6), $CReal4(0.6)  ;Shows what it means
    .endif
    OCall xsi.ShowChecks
    OCall xsi.WriteOptions
    xor eax, eax

  .elseif ax == IDM_SCORES
    .if [xsi].dPage == MENU_NONE
      mov [xsi].dPage, MENU_SCORES
      mov [xsi].dPlace, SCORE_COUNT
    .endif
    xor eax, eax

  .elseif ax == IDM_END
    mov [xsi].bPause, FALSE
    OCall [xsi].Game::PinGame.GiveUp
    OCall xsi.ShowChecks
    xor eax, eax

  .elseif ax >= IDM_VIEW0 && ax < IDM_VIEW0 + VIEW_COUNT
    movzx eax, ax
    sub eax, IDM_VIEW0
    OCall xsi.ChooseView, eax
    xor eax, eax

  .elseif ax == IDM_NEXT_VIEW || ax == IDM_LAST_VIEW
    mov ecx, 1
    .if ax == IDM_LAST_VIEW
      mov ecx, VIEW_COUNT - 1
    .endif
    mov eax, [xsi].View.dView
    add eax, ecx
    .if eax >= VIEW_COUNT
      sub eax, VIEW_COUNT
    .endif
    OCall xsi.ChooseView, eax
    xor eax, eax

  .elseif ax == IDM_INFO
    xor [xsi].bShowInfo, TRUE
    OCall xsi.ShowChecks
    xor eax, eax

  .elseif ax == IDM_FULL_SCREEN
    OCall xsi.ToggleFullScreen
    xor eax, eax

  .elseif ax == IDM_ABOUT
    OCall xsi.ReleaseKeys
    OCall xsi.StopRolling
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
  OCall xsi.StopRolling
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnEnterSize
; Purpose:    Event procedure for WM_ENTERSIZEMOVE message: the pictures are scaled at the end.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnEnterSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bSizing, TRUE
  OCall xsi.ReleaseKeys
  OCall xsi.StopRolling
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnExitSize
; Purpose:    Event procedure for WM_EXITSIZEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnExitSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bSizing, FALSE
  OCall xsi.Layout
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
    .if [xsi].bReady != FALSE
      OCall xsi.StopRolling
    .endif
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

Method Application.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dCommand:DWORD, dMenu:DWORD

  SetObject xsi
  movzx ebx, BYTE ptr wParam
  mov edi, [xsi].bPadText                               ;The text on the screen names the button A
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  mov ecx, DWORD ptr lParam
  .if ecx & 40000000h                                   ;Repetition
    xor eax, eax
    ExitMethod
  .endif
  mov dCommand, 0
  mov dMenu, $32($OCall(xsi.CurrentMenu))
  mov ecx, [xsi].Game.dState
  .if ebx == VK_F2
    mov dCommand, IDM_RESTART
  .elseif ebx == VK_F3
    mov dCommand, IDM_INFO
  .elseif ebx == VK_F4
    mov dCommand, IDM_SOUND
  .elseif ebx == VK_F11
    mov dCommand, IDM_FULL_SCREEN
  .elseif dMenu == MENU_NAME
    OCall xsi.MenuKey, ebx                              ;The characters come with WM_CHAR
  .elseif ebx == "C"
    mov dCommand, IDM_NEXT_VIEW
  .elseif dMenu != MENU_NONE
    .if ebx == "A" && edi != FALSE
      mov ebx, VK_RETURN
    .endif
    OCall xsi.MenuKey, ebx
  .elseif ecx == STATE_OVER
    .if ebx == VK_RETURN || (ebx == "A" && edi != FALSE)
      mov dCommand, IDM_RESTART
    .elseif ebx == VK_ESCAPE && [xsi].bScoreDone != FALSE
      mov [xsi].Game.dState, STATE_DEMO                 ;To the title
    .endif
  .elseif ebx == VK_ESCAPE
    mov dCommand, IDM_PAUSE
  .else
    .if ebx == "Q"
      OCall [xsi].Game::PinGame.Push, PUSH_LEFT
    .elseif ebx == VK_UP
      OCall [xsi].Game::PinGame.Push, PUSH_UP
    .elseif ebx == "P"
      OCall [xsi].Game::PinGame.Push, PUSH_RIGHT
    .elseif ebx == "A" && edi != FALSE && ecx == STATE_LAUNCH
      mov [xsi].bKeyA, TRUE                             ;Like Space, until it is released
    .endif
    mov [xsi + xbx].$Obj(Application).bKeys, TRUE
  .endif
  .if dCommand != 0
    invoke PostMessage, [xsi].hWnd, WM_COMMAND, dCommand, 0
  .endif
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
  .if eax == "A"
    mov [xsi].bKeyA, FALSE
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSysKeyUp
; Purpose:    Event procedure for WM_SYSKEYUP message: a key that is released while Alt is pressed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSysKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.OnKeyUp, wParam, lParam
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButton
; Purpose:    Event procedure for WM_LBUTTONDOWN message: use the menu, go on or left flipper.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  OCall xsi.FindItem, lParam
  .if eax < MENU_ITEMS
    mov [xsi].dChoice, eax
    OCall xsi.UseItem, 0
  .elseif [xsi].dPage == MENU_SCORES || ([xsi].dPage == MENU_NONE && [xsi].bPause != FALSE)
    OCall xsi.PadKey, VK_ESCAPE
  .elseif [xsi].dPage == MENU_NAME || ([xsi].Game.dState == STATE_OVER && [xsi].bScoreDone != FALSE)
    OCall xsi.PadKey, VK_RETURN
  .else
    lea xax, [xsi].bMouseL
    OCall xsi.HoldButton, xax, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.HoldButton
; Purpose:    A mouse button is pressed: use it for the game if no menu is open.
; Arguments:  Arg1: -> DWORD, gets TRUE.
;             Arg2: lParam of the mouse message.
; Return:     Nothing.

Method Application.HoldButton, uses xsi, pButton:POINTER, lParam:LPARAM
  SetObject xsi
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  movsx ecx, SWORD ptr lParam[2]
  sub ecx, [xsi].dCaptionHeight
  sub ecx, [xsi].dBarHeight                             ;Place in the picture
  .if SDWORD ptr ecx >= 0
    .if $32($OCall(xsi.CurrentMenu)) == MENU_NONE
      mov xax, pButton
      mov DWORD ptr [xax], TRUE
      invoke SetCapture, [xsi].hWnd                     ;The release comes to this window in any case
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FreeButton
; Purpose:    A mouse button was released: give the mouse free after the last one.
; Arguments:  None.
; Return:     Nothing.

Method Application.FreeButton, uses xsi
  SetObject xsi
  mov eax, [xsi].bMouseL
  or eax, [xsi].bMouseR
  or eax, [xsi].bMouseM
  .if eax == FALSE
    .if $invoke(GetCapture) == [xsi].hWnd
      invoke ReleaseCapture
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message: release the left flipper.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bMouseL, FALSE
  OCall xsi.FreeButton
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMButton
; Purpose:    Event procedure for WM_MBUTTONDOWN message: pull the plunger.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  lea xax, [xsi].bMouseM
  OCall xsi.HoldButton, xax, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMButtonUp
; Purpose:    Event procedure for WM_MBUTTONUP message: launch the ball.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bMouseM, FALSE
  OCall xsi.FreeButton
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButton
; Purpose:    Event procedure for WM_RBUTTONDOWN message: right flipper.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  lea xax, [xsi].bMouseR
  OCall xsi.HoldButton, xax, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message: release the right flipper.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bMouseR, FALSE
  OCall xsi.FreeButton
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message: push the table, up to the right.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.CurrentMenu)) == MENU_NONE
    mov [xsi].bPadUsed, FALSE                           ;The texts name the keys again
    invoke GetTickCount
    mov ecx, eax
    sub ecx, [xsi].dPushTick
    .if ecx > PUSH_PAUSE                                ;One turn sends many messages: no tilt
      mov [xsi].dPushTick, eax
      .if SWORD ptr wParam[2] < 0
        OCall [xsi].Game::PinGame.Push, PUSH_LEFT
      .else
        OCall [xsi].Game::PinGame.Push, PUSH_RIGHT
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
; Method:     Application.OnDpiChanged
; Purpose:    Event procedure for WM_DPICHANGED message: the window is on a monitor with another scaling
;             or the scaling was changed.
; Arguments:  Arg1: wParam, not used.
;             Arg2: lParam, -> RECT.
; Return:     xax = 0.

Method Application.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, WORD ptr wParam
  mov [xsi].dDpi, eax                                   ;NeoWindow: height of the caption
  .if [xsi].bRestore == FALSE
    invoke DpiFollow, [xsi].hWnd, lParam, [xsi].bFullScreen
  .endif
  invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  OCall xsi.MakeFonts                                   ;The picture may still have the same size
  mov [xsi].View.bAll, TRUE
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
  .if [xsi].bSizing == FALSE || [xsi].View.pPixels == NULL ;Otherwise the old picture is shown in the new size
    OCall xsi.GetWorkRect, addr Rct
    mov ebx, Rct.right
    mov edi, Rct.bottom
    sub edi, Rct.top
    .if SDWORD ptr ebx > 0 && SDWORD ptr edi > 0 && $invoke(IsIconic, [xsi].hWnd) == FALSE
      .if ebx != [xsi].View.dWinX || edi != [xsi].View.dWinY
        OCall [xsi].View::PinView.SetSize, ebx, edi
        .if eax != FALSE
          OCall xsi.MakeFonts
          OCall xsi.DrawPicture                         ;The window is never empty
          invoke InvalidateRect, [xsi].hWnd, NULL, FALSE
        .endif
      .endif
    .endif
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
; Purpose:    Buttons and stick of the game controller that act once per movement.
; Arguments:  None.
; Return:     Nothing.

PAD_UP              equ   1
PAD_DOWN            equ   2
PAD_LEFT            equ   4
PAD_RIGHT           equ   8

Method Application.ReadPad, uses xbx xdi xsi
  local dMenu:DWORD

  SetObject xsi
  ;The stick pushes the table once per movement
  xor ebx, ebx
  movss xmm0, [xsi].Pad.State.r4LX
  comiss xmm0, $CReal4(0.6)
  .if !CARRY?
    or ebx, PAD_RIGHT
  .endif
  comiss xmm0, $CReal4(-0.6)
  .if CARRY?
    or ebx, PAD_LEFT
  .endif
  movss xmm0, [xsi].Pad.State.r4LY
  comiss xmm0, $CReal4(0.6)
  .if !CARRY?
    or ebx, PAD_UP
  .endif
  comiss xmm0, $CReal4(-0.6)
  .if CARRY?
    or ebx, PAD_DOWN
  .endif
  mov dMenu, $32($OCall(xsi.CurrentMenu))
  .if eax != MENU_NONE                                  ;The cross works in the menus too
    mov ecx, [xsi].Pad.State.dButtons
    .if ecx & XINPUT_GAMEPAD_DPAD_UP
      or ebx, PAD_UP
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_DOWN
      or ebx, PAD_DOWN
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_LEFT
      or ebx, PAD_LEFT
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_RIGHT
      or ebx, PAD_RIGHT
    .endif
  .endif
  mov edi, [xsi].dPadStick
  mov [xsi].dPadStick, ebx
  not edi
  and edi, ebx                                          ;New directions
  .if edi != 0
    m2m [xsi].r4Repeat, $CReal4(0.4), eax
  .elseif ebx != 0
    ;r4Repeat = r4Repeat - r4Time
    movss xmm0, [xsi].r4Repeat
    subss xmm0, [xsi].r4Time
    movss [xsi].r4Repeat, xmm0
    ;If r4Repeat < 0
    movss xmm0, [xsi].r4Repeat
    comiss xmm0, $CReal4(0.0)
    .if CARRY?
      m2m [xsi].r4Repeat, $CReal4(0.1), eax
      .if dMenu == MENU_NAME
        mov edi, ebx                                    ;A held stick goes through the letters
      .endif
    .endif
  .endif
  .if dMenu == MENU_NAME
    .if edi & PAD_UP
      OCall xsi.TurnLetter, -1
    .elseif edi & PAD_DOWN
      OCall xsi.TurnLetter, 1
    .elseif edi & PAD_LEFT
      OCall xsi.ChangeName, 8                           ;Delete
    .elseif edi & PAD_RIGHT
      mov [xsi].bNewName, FALSE
      OCall xsi.ChangeName, "A"
    .endif
  .elseif dMenu != MENU_NONE
    xor eax, eax
    .if edi & PAD_UP
      mov eax, VK_UP
    .elseif edi & PAD_DOWN
      mov eax, VK_DOWN
    .elseif edi & PAD_LEFT
      mov eax, VK_LEFT
    .elseif edi & PAD_RIGHT
      mov eax, VK_RIGHT
    .endif
    .if eax != 0
      OCall xsi.PadKey, eax
    .endif
  .else
    .if edi & PAD_LEFT
      OCall [xsi].Game::PinGame.Push, PUSH_LEFT
    .elseif edi & PAD_RIGHT
      OCall [xsi].Game::PinGame.Push, PUSH_RIGHT
    .elseif edi & PAD_UP
      OCall [xsi].Game::PinGame.Push, PUSH_UP
    .endif
  .endif

  mov ecx, [xsi].Pad.State.dPressed
  mov eax, [xsi].Game.dState
  xor ebx, ebx                                          ;Key
  .if dMenu != MENU_NONE
    .if ecx & XINPUT_GAMEPAD_A
      mov ebx, VK_RETURN
    .elseif ecx & XINPUT_GAMEPAD_START
      mov ebx, VK_ESCAPE
      .if dMenu == MENU_TITLE
        mov ebx, VK_F2
      .endif
    .elseif ecx & XINPUT_GAMEPAD_B
      mov ebx, VK_ESCAPE
    .elseif ecx & XINPUT_GAMEPAD_Y && dMenu != MENU_NAME
      mov ebx, "C"
    .endif
  .elseif eax == STATE_OVER
    .if ecx & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_START)
      mov ebx, VK_F2
    .elseif ecx & XINPUT_GAMEPAD_B
      mov ebx, VK_ESCAPE
    .endif
  .elseif ecx & XINPUT_GAMEPAD_START
    mov ebx, VK_ESCAPE
  .elseif ecx & XINPUT_GAMEPAD_Y
    mov ebx, "C"
  .endif
  .if ebx != 0
    OCall xsi.PadKey, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReadInputs
; Purpose:    Give the buttons of the flippers and of the plunger to the game.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadInputs, uses xbx xsi
  local bLeft:DWORD, bRight:DWORD, bLaunch:DWORD

  SetObject xsi
  xor eax, eax
  mov bLeft, eax
  mov bRight, eax
  mov bLaunch, eax
  .if [xsi].bKeys[VK_LEFT] != FALSE || ([xsi].bKeys["A"] != FALSE && [xsi].bKeyA == FALSE) || [xsi].bMouseL != FALSE
    mov bLeft, TRUE
  .endif
  .if [xsi].bKeys[VK_RIGHT] != FALSE || [xsi].bKeys["L"] != FALSE || [xsi].bMouseR != FALSE
    mov bRight, TRUE
  .endif
  .if [xsi].bKeys[VK_SPACE] != FALSE || [xsi].bKeyA != FALSE || [xsi].bMouseM != FALSE
    mov bLaunch, TRUE
  .endif
  .if [xsi].bPad != FALSE
    mov ecx, [xsi].Pad.State.dButtons
    .if ecx & XINPUT_GAMEPAD_LEFT_SHOULDER
      mov bLeft, TRUE
    .endif
    .if ecx & XINPUT_GAMEPAD_RIGHT_SHOULDER
      mov bRight, TRUE
    .endif
    .if ecx & XINPUT_GAMEPAD_A
      mov bLaunch, TRUE
    .endif
  .endif
  OCall [xsi].Game::PinGame.SetFlipper, 0, bLeft
  OCall [xsi].Game::PinGame.SetFlipper, 1, bRight
  OCall [xsi].Game::PinGame.SetPlunger, bLaunch
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReleaseKeys
; Purpose:    Forget all pressed keys.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReleaseKeys, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].bKeys, 256                 ;256 = size of bKeys
  mov [xsi].bKeyA, FALSE
  m2z [xsi].bMouseL
  m2z [xsi].bMouseR
  m2z [xsi].bMouseM
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StopRolling
; Purpose:    Switch the sound of the rolling balls and the motors of the game controller off.
; Arguments:  None.
; Return:     Nothing.

Method Application.StopRolling, uses xsi
  SetObject xsi
  OCall [xsi].Sound::SoundMixer.PlayLoop, 0, SND_ROLL, $CReal4(0.0), $CReal4(0.0), $CReal4(1.0)
  OCall [xsi].Sound::SoundMixer.PlayLoop, 1, SND_WIRE, $CReal4(0.0), $CReal4(0.0), $CReal4(1.0)
  OCall [xsi].Pad::XInputPad.StopRumble
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartGame
; Purpose:    Start a new game.
; Arguments:  None.
; Return:     Nothing.

Method Application.StartGame, uses xsi
  SetObject xsi
  .if [xsi].dPage == MENU_NAME
    OCall xsi.StoreName
  .elseif [xsi].bScoreDone == FALSE && [xsi].Game.dState == STATE_OVER
    OCall xsi.CheckScore, $CReal4(9.0)                  ;The name first
    .if [xsi].dPage != MENU_NONE
      ExitMethod
    .endif
  .endif
  mov [xsi].dPage, MENU_NONE
  mov [xsi].bScoreDone, FALSE
  m2z [xsi].r4OverTime
  mov [xsi].bPause, FALSE
  OCall xsi.ShowChecks
  OCall [xsi].Game::PinGame.Start
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowPicture
; Purpose:    Copy the picture to the window.
; Arguments:  Arg1: Device context of the window.
; Return:     Nothing.

Method Application.ShowPicture, uses xbx xdi xsi, hDC:HDC
  local r4Item:REAL4, sdX:SDWORD, sdY:SDWORD, Rct:RECT

  SetObject xsi
  .if [xsi].View.pPixels != NULL
    OCall xsi.GetWorkRect, addr Rct
    mov ebx, Rct.right
    mov edi, Rct.bottom
    sub edi, Rct.top
    .if SDWORD ptr ebx > 0 && SDWORD ptr edi > 0
      .if ebx != [xsi].View.dWinX || edi != [xsi].View.dWinY
        ;The user changes the size of the window
        invoke SetStretchBltMode, hDC, COLORONCOLOR
        invoke StretchBlt, hDC, 0, Rct.top, ebx, edi, [xsi].View.hShow, 0, 0, [xsi].View.dWinX, [xsi].View.dWinY, SRCCOPY
      .else
        ;A push moves the picture by some pixels, but not over the caption
        ;r4Item = Game.r4ShakeX*View.r4Scale*12
        movss xmm0, [xsi].Game.r4ShakeX
        mulss xmm0, [xsi].View.r4Scale
        mulss xmm0, $CReal4(12.0)
        movss r4Item, xmm0
        cvtss2si eax, r4Item
        mov sdX, eax
        ;r4Item = Game.r4ShakeY*View.r4Scale*12
        movss xmm0, [xsi].Game.r4ShakeY
        mulss xmm0, [xsi].View.r4Scale
        mulss xmm0, $CReal4(12.0)
        movss r4Item, xmm0
        cvtss2si eax, r4Item
        mov ebx, eax
        add eax, Rct.top
        mov sdY, eax
        xor ecx, ecx                                    ;First row
        .if SDWORD ptr ebx < 0
          mov ecx, ebx
          neg ecx
          m2m sdY, Rct.top, eax
        .endif
        mov ebx, ecx
        sub edi, ecx
        invoke BitBlt, hDC, sdX, sdY, [xsi].View.dWinX, edi, [xsi].View.hShow, 0, ebx, SRCCOPY
      .endif
      invoke GdiFlush                                   ;The next picture is drawn without GDI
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
  mov eax, [xsi].bPause
  shl eax, 3                                            ;MF_CHECKED = 8
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_PAUSE, dItem
  mov eax, [xsi].bSoundOn
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_SOUND, dItem
  mov eax, [xsi].bRumble
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_RUMBLE, dItem
  mov eax, [xsi].View.dView
  add eax, IDM_VIEW0
  invoke CheckMenuRadioItem, xbx, IDM_VIEW0, IDM_VIEW0 + VIEW_COUNT - 1, eax, MF_BYCOMMAND
  mov eax, [xsi].bShowInfo
  shl eax, 3
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_INFO, dItem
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
  c2m WC.lpszClassName, offset szPinballApp, xax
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
; Method:     Application.ReadOptions
; Purpose:    Read the options of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReadOptions, uses xsi
  local cPath[MAX_PATH + 32]:CHR

  SetObject xsi
  invoke PinFilePath, addr cPath, $OfsCStr("Pinball3D.ini")
  for Item, <bSoundOn, bRumble>
    invoke GetPrivateProfileInt, $OfsCStr("Options"), $OfsCStr("&Item"), [xsi].Item, addr cPath
    .if eax > 1
      mov eax, 1
    .endif
    mov [xsi].Item, eax
  endm
  invoke GetPrivateProfileInt, $OfsCStr("Options"), $OfsCStr("dView"), VIEW_WHOLE, addr cPath
  .if eax < VIEW_COUNT
    mov [xsi].dStartView, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WriteOptions
; Purpose:    Store the options of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.WriteOptions, uses xsi
  local cPath[MAX_PATH + 32]:CHR, cValue[8]:CHR

  SetObject xsi
  invoke PinFilePath, addr cPath, $OfsCStr("Pinball3D.ini")
  for Item, <bSoundOn, bRumble>
    invoke wsprintf, addr cValue, $OfsCStr("%u"), [xsi].Item
    invoke WritePrivateProfileString, $OfsCStr("Options"), $OfsCStr("&Item"), addr cValue, addr cPath
  endm
  invoke wsprintf, addr cValue, $OfsCStr("%u"), [xsi].View.dView
  invoke WritePrivateProfileString, $OfsCStr("Options"), $OfsCStr("dView"), addr cValue, addr cPath
MethodEnd
