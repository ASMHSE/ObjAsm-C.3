; ==================================================================================================
; Title:      Hover3D_Main.inc
; Author:     G. Friedrich
; Version:    See Hover3D.asm
; Purpose:    ObjAsm Hover3D Application.
; ==================================================================================================


CLSSTYLE            equ   0
APPSTYLE            equ   WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN
APPEXSTYLE          equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH        equ   1280                          ;Sizes in pixels at 96 DPI
CLIENT_HEIGHT       equ   720
MIN_WIDTH           equ   480                           ;Smallest window
MIN_HEIGHT          equ   360
MAP_SIZE            equ   170                           ;Size of the map, at a picture height of 720 pixels
HUD_MARGIN          equ   18                            ;Distance of the texts to the edge [pixel], see dMargin
TRACK_COUNT         equ   3

SCREEN_MENU         equ   0                             ;The computer drives in the background
SCREEN_RACE         equ   1
SCREEN_CUP          equ   2                             ;Points after a race of the cup
MOUSE_WAKE          equ   6                             ;The mouse steers after this movement [pixel]
CLICK_WAIT          equ   1000                          ;A click acts so long after the end of the race [ms]

KIND_FIGHT          equ   0                             ;The same order as IDM_KIND
KIND_TIME           equ   1
KIND_CUP            equ   2
KIND_COUNT          equ   3

ROW_START           equ   0                             ;Lines of the menu
ROW_KIND            equ   1
ROW_TRACK           equ   2
ROW_LEVEL           equ   3
ROW_SOUND           equ   4
ROW_EXIT            equ   5
ROW_COUNT           equ   6

CStr szHoverApp, "OAC_Hover3D"

Object Application, ApplicationID, NeoApp               ;Window with the menu in its caption
  StaticMethod      ChangeRow,    SDWORD
  StaticMethod      ChooseTrack,  DWORD
  RedefineMethod    Done
  StaticMethod      DrawCup
  StaticMethod      DrawInfo
  StaticMethod      DrawMap
  StaticMethod      DrawMenu
  StaticMethod      DrawPicture
  RedefineMethod    Init
  StaticMethod      IsInPicture,  LPARAM
  StaticMethod      LoadTrack
  StaticMethod      NextPicture
  StaticMethod      NextRace
  StaticMethod      MakeFonts
  RedefineMethod    Layout
  RedefineMethod    OnActivate,   WPARAM, LPARAM
  RedefineMethod    OnDpiChanged, WPARAM, LPARAM
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnNeoCapColor, WPARAM, LPARAM
  RedefineMethod    OnSysCommand, WPARAM, LPARAM
  RedefineMethod    Paint,        PRECT
  StaticMethod      DrawResults
  StaticMethod      HoldButton,   POINTER
  StaticMethod      FreeButton
  StaticMethod      IsDriving
  StaticMethod      PadKey,       DWORD
  StaticMethod      UpdateMouse
  StaticMethod      ReadKeys
  StaticMethod      AdaptSize
  StaticMethod      ReadPad
  StaticMethod      RowAt,        LPARAM
  StaticMethod      ShakePad
  StaticMethod      SetPart,      REAL4
  StaticMethod      SetRace,      DWORD, DWORD, DWORD
  StaticMethod      ShowChecks
  StaticMethod      ShowMenu
  StaticMethod      StartRace
  StaticMethod      ReleaseKeys
  StaticMethod      ShowPicture,  HDC
  StaticMethod      StopLoops
  StaticMethod      Startup
  StaticMethod      ToggleFullScreen

  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnEnterMenu,  WM_ENTERMENULOOP
  VirtualEvent      OnGetMinMaxInfo, WM_GETMINMAXINFO
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButton,    WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,  WM_LBUTTONUP
  VirtualEvent      OnMButton,    WM_MBUTTONDOWN
  VirtualEvent      OnMButtonUp,  WM_MBUTTONUP
  VirtualEvent      OnMouseMove,  WM_MOUSEMOVE
  VirtualEvent      OnRButton,    WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,  WM_RBUTTONUP
  VirtualEvent      OnSetCursor,  WM_SETCURSOR
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP
  VirtualEvent      OnWheel,      WM_MOUSEWHEEL

  Embed     Menu,   NeoMenu
  Embed     Scene,  D3Scene                             ;D3Engine objects of the game
  Embed     Camera, D3RasterCamera                      ;Size of the window
  Embed     Small,  D3RasterCamera                      ;Smaller picture for slow processors, see AdaptSize
  Embed     Light,  SceneLight                          ;Second pass over the picture
  Embed     Models, SceneModels                         ;Gliders
  Embed     Track,  HoverTrack
  Embed     Race,   HoverRace
  Embed     Sound,  SoundMixer
  Embed     Pad,    XInputPad                           ;Game controller

  DefineVariable    r4Time,       REAL4,    0.0         ;Time step of this picture [s]
  DefineVariable    qCounter,     QWORD,    0
  DefineVariable    qFrequency,   QWORD,    1
  DefineVariable    r4RenderMs,   REAL4,    0.0         ;Average time to draw a picture
  DefineVariable    r4StepMs,     REAL4,    16.0        ;Average time between pictures
  DefineVariable    r4Part,       REAL4,    1.0         ;Size of the calculated picture, 1 = window
  DefineVariable    dSlow,        DWORD,    0           ;Number of slow or fast pictures one after the other
  DefineVariable    dFast,        DWORD,    0
  DefineVariable    dLook,        DWORD,    -1          ;THEME_xxx that Light shows
  DefineVariable    r4Clock,      REAL4,    0.0         ;[s], waves
  DefineVariable    bActive,      DWORD,    FALSE
  DefineVariable    bPause,       DWORD,    FALSE
  DefineVariable    bFullScreen,  DWORD,    FALSE
  DefineVariable    bShowMap,     DWORD,    TRUE
  DefineVariable    bShowInfo,    DWORD,    FALSE
  DefineVariable    bSoundOn,     DWORD,    TRUE
  DefineVariable    dTrack,       DWORD,    0           ;0..TRACK_COUNT - 1
  DefineVariable    dScreen,      DWORD,    SCREEN_MENU
  DefineVariable    dKind,        DWORD,    KIND_FIGHT
  DefineVariable    dRow,         DWORD,    ROW_START
  DefineVariable    sdMouseX,     SDWORD,   0           ;Last place of the pointer in the window
  DefineVariable    sdMouseY,     SDWORD,   0
  DefineVariable    sdRestX,      SDWORD,   0           ;Pointer when the mouse did not steer
  DefineVariable    sdRestY,      SDWORD,   0
  DefineVariable    bMouse,       DWORD,    FALSE       ;The mouse steers, until a key or the controller steers
  DefineVariable    bMouseHeld,   DWORD,    FALSE       ;The pointer stays in the window and is hidden
  DefineVariable    bGas,         DWORD,    FALSE       ;Left mouse button
  DefineVariable    bBrake,       DWORD,    FALSE       ;Right mouse button
  DefineVariable    bWheel,       DWORD,    FALSE       ;Pressed wheel
  DefineVariable    dDoneTick,    DWORD,    0           ;Last time when the race was not finished [ms]
  DefineVariable    dRound,       DWORD,    0           ;Finished races of the cup
  DefineVariable    dPoints,      DWORD,    RACE_GLIDERS dup(0)
  DefineVariable    dGains,       DWORD,    RACE_GLIDERS dup(0)   ;Points of the last race
  DefineVariable    bPad,         DWORD,    FALSE       ;A game controller is connected
  DefineVariable    bPadUsed,     DWORD,    FALSE       ;The controller was used after the last key or click
  DefineVariable    bPadText,     DWORD,    FALSE       ;The texts name the buttons of the controller
  DefineVariable    dPadStick,    DWORD,    0           ;PAD_xxx, directions of the left stick in the menu
  DefineVariable    r4PadHit,     REAL4,    0.0         ;Values of the last picture, for the vibration
  DefineVariable    r4PadDead,    REAL4,    0.0
  DefineVariable    r4PadBoost,   REAL4,    0.0
  DefineVariable    r4PadStun,    REAL4,    0.0
  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    dMargin,      DWORD,    HUD_MARGIN  ;HUD_MARGIN in the DPI of the window
  DefineVariable    hTextFont,    HFONT,    0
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

TextureNames      POINTER   offset szTexSoil, offset szTexCliff, offset szTexRoad, offset szTexBarrier
                  POINTER   offset szTexBoost, offset szTexShield, offset szTexArrow, offset szTexChecker
                  POINTER   offset szTexPlant, offset szTexSnow, offset szTexTunnel
                  POINTER   offset szTexCityWall, offset szTexCityRoad, offset szTexCityBarrier
                  POINTER   offset szTexIceRoad, offset szTexIceBarrier, offset szTexLamp, offset szTexMetal
CStr szTexSoil,        "TEX_SOIL"
CStr szTexCliff,       "TEX_CLIFF"
CStr szTexRoad,        "TEX_ROAD"
CStr szTexBarrier,     "TEX_BARRIER"
CStr szTexBoost,       "TEX_BOOST"
CStr szTexShield,      "TEX_SHIELD"
CStr szTexArrow,       "TEX_ARROW"
CStr szTexChecker,     "TEX_CHECKER"
CStr szTexPlant,       "TEX_PLANT"
CStr szTexTunnel,      "TEX_TUNNEL"
CStr szTexCityWall,    "TEX_CITY_WALL"
CStr szTexCityRoad,    "TEX_CITY_ROAD"
CStr szTexCityBarrier, "TEX_CITY_BARRIER"
CStr szTexIceRoad,     "TEX_ICE_ROAD"
CStr szTexIceBarrier,  "TEX_ICE_BARRIER"
CStr szTexLamp,        "TEX_LAMP"
CStr szTexSnow,        "TEX_SNOW"
CStr szTexMetal,       "TEX_METAL"

.code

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
  OCall [xsi].Pad::XInputPad.Done
  OCall [xsi].Sound::SoundMixer.Done
  OCall [xsi].Race::HoverRace.Done
  OCall [xsi].Track::HoverTrack.Done
  OCall [xsi].Models::SceneModels.Done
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
; Procedure:  FormatLapTime
; Purpose:    Write a time as text: m:ss.ttt
; Arguments:  Arg1: -> Buffer.
;             Arg2: Time [s].
; Return:     Nothing.

FormatLapTime proc pBuffer:POINTER, r4Seconds:REAL4
  local dMilli:DWORD, dSec:DWORD, dMin:DWORD

  fld r4Seconds
  fmul r4Thousand
  fistp dMilli
  mov eax, dMilli
  xor edx, edx
  mov ecx, 1000                                         ;ms per second
  div ecx
  mov dMilli, edx
  xor edx, edx
  mov ecx, 60                                           ;Seconds per minute
  div ecx
  mov dMin, eax
  mov dSec, edx
  invoke wsprintf, pBuffer, $OfsCStr("%u:%02u.%03u"), dMin, dSec, dMilli
  ret
FormatLapTime endp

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
  add eax, 270                                          ;;Upper edge of the first line
  imul eax, [xsi].dUnit
  shr eax, 4
endm

CupPlace proto :POINTER, :DWORD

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
    comiss xmm0, $CReal4(11.0)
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
    comiss xmm0, r4TkOne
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
  local cText[256]:CHR, cTime[32]:CHR, Rct:RECT, dFps:DWORD, dMs10:DWORD, dTenth:DWORD, sdValue:SDWORD, dColor:DWORD
  local pSign:POINTER, r4Lap:REAL4, pHint:POINTER

  SetObject xsi
  lea xdi, [xsi].Race.Player
  mov xbx, [xsi].Camera.hDC
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke SetBkMode, xbx, TRANSPARENT
  m2m Rct.left, [xsi].dMargin, eax
  mov Rct.top, 12                                       ;Distance to the upper edge
  mov eax, [xsi].Camera.dSizeX
  sub eax, [xsi].dMargin
  mov Rct.right, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, 12                                           ;Distance to the lower edge
  mov Rct.bottom, eax

  .if [xsi].bShowInfo != FALSE
    lea xdi, [xsi].Camera
    .if [xsi].Small.pPixels != NULL
      lea xdi, [xsi].Small
    .endif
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
    invoke wsprintf, addr cText, $OfsCStr("%u fps, %u.%u ms, %u triangles, %u of %u meshes, %u threads, %u x %u"), \
                     dFps, dMs10, dTenth, [xdi].$Obj(D3RasterCamera).dTriCount, [xsi].Track.dDrawn, [xsi].Track.dMeshCount, \
                     [xdi].$Obj(D3RasterCamera).dThreads, [xdi].$Obj(D3RasterCamera).dSizeX, [xdi].$Obj(D3RasterCamera).dSizeY
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 255, 255)
    lea xdi, [xsi].Race.Player
  .endif

  .if [xsi].dScreen != SCREEN_RACE
    .if [xsi].dScreen == SCREEN_MENU
      OCall xsi.DrawMenu
    .else
      OCall xsi.DrawCup
    .endif
    invoke GdiFlush
    ExitMethod
  .endif

  ;Laps, right side
  invoke SelectObject, xbx, [xsi].hBigFont
  m2z r4Lap
  .if [xdi].GLIDER.dLaps != 0 || [xdi].GLIDER.r4Progress < 80000000h ;Not negative: it has passed the start line
    m2m r4Lap, [xdi].GLIDER.r4LapTime, eax
  .endif
  invoke FormatLapTime, addr cTime, r4Lap
  mov eax, [xdi].GLIDER.dLaps
  inc eax
  mov sdValue, eax
  .if [xsi].Race.dMode == RACE_MODE_FIGHT
    .if eax > RACE_LAPS
      mov sdValue, RACE_LAPS
      invoke FormatLapTime, addr cTime, [xdi].GLIDER.r4RaceTime
    .elseif [xsi].Race.dState == RACE_COUNTDOWN
      invoke FormatLapTime, addr cTime, $CReal4(0.0)
    .else
      invoke FormatLapTime, addr cTime, [xsi].Race.r4Count
    .endif
    invoke wsprintf, addr cText, $OfsCStr("Lap %u/%u    %s"), sdValue, RACE_LAPS, addr cTime
  .else
    invoke wsprintf, addr cText, $OfsCStr("Lap %u    %s"), sdValue, addr cTime
  .endif
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(255, 255, 255)
  invoke SelectObject, xbx, [xsi].hTextFont
  Scaled 40                                             ;"Scaled": pixels at a picture height of 720
  add Rct.top, eax
  .if [xsi].Race.dMode == RACE_MODE_FIGHT
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke wsprintf, addr cText, $OfsCStr("Place %u/%u"), [xdi].GLIDER.dPlace, RACE_GLIDERS
    mov dColor, $RGB(255, 255, 255)
    .if [xdi].GLIDER.dPlace == 1
      mov dColor, $RGB(255, 206, 70)
    .endif
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, dColor
    invoke SelectObject, xbx, [xsi].hTextFont
    Scaled 42
    add Rct.top, eax
  .endif
  .if [xdi].GLIDER.r4LastLap != 0
    invoke FormatLapTime, addr cTime, [xdi].GLIDER.r4LastLap
    invoke wsprintf, addr cText, $OfsCStr("Last lap  %s"), addr cTime
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(255, 236, 190)
    Scaled 24
    add Rct.top, eax
  .endif
  .if [xsi].Race.r4Best != 0 && [xsi].Race.dMode == RACE_MODE_TIME
    invoke FormatLapTime, addr cTime, [xsi].Race.r4Best
    invoke wsprintf, addr cText, $OfsCStr("Best lap  %s"), addr cTime
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(150, 255, 170)
  .endif
  mov Rct.top, 12

  ;Speed and shield, left side
  invoke SelectObject, xbx, [xsi].hBigFont
  fld [xdi].GLIDER.r4Speed
  fabs
  fmul r4RcKmh
  fistp sdValue
  mov dColor, $RGB(255, 255, 255)
  .if [xdi].GLIDER.r4Boost != 0
    mov dColor, $RGB(255, 206, 70)
  .endif
  invoke wsprintf, addr cText, $OfsCStr("%u km/h"), sdValue
  Scaled 22
  sub Rct.bottom, eax
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, dColor
  .if [xdi].GLIDER.dExtra != EXTRA_NONE
    mov dColor, $RGB(255, 206, 70)
    c2m pSign, $OfsCStr("Turbo"), xax
    .if [xdi].GLIDER.dExtra == EXTRA_ARMOR
      mov dColor, $RGB(130, 255, 190)
      c2m pSign, $OfsCStr("Shield"), xax
    .elseif [xdi].GLIDER.dExtra == EXTRA_PULSE
      mov dColor, $RGB(130, 230, 255)
      c2m pSign, $OfsCStr("Pulse"), xax
    .endif
    SelectHint pHint, "Ctrl", "A"
    invoke wsprintf, addr cText, $OfsCStr("%s  [%s]"), pSign, pHint
    Scaled 44
    sub Rct.bottom, eax
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, dColor
    Scaled 44
    add Rct.bottom, eax
  .endif
  Scaled 22
  add Rct.bottom, eax

  ;Middle: countdown, results, warnings
  mov eax, [xsi].Camera.dSizeY
  shr eax, 2
  mov Rct.top, eax
  .if [xsi].bPause != FALSE
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("Pause"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    Scaled 96
    add Rct.top, eax
    invoke SelectObject, xbx, [xsi].hTextFont
    SelectHint pHint, "Esc or click: go on    F2: restart    Enter: menu", "A: go on    Y: restart    B: menu"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
  .elseif [xsi].Race.dState == RACE_COUNTDOWN
    invoke SelectObject, xbx, [xsi].hHugeFont
    movss xmm0, [xsi].Race.r4Count
    addss xmm0, $CReal4(0.999)
    cvttss2si eax, xmm0
    mov sdValue, eax
    invoke wsprintf, addr cText, $OfsCStr("%u"), sdValue
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
  .elseif [xsi].Race.dState == RACE_DONE
    OCall xsi.DrawResults
  .elseif [xdi].GLIDER.r4Dead != 0
    invoke SelectObject, xbx, [xsi].hBigFont
    c2m pSign, $OfsCStr("The shield is empty: repair"), xax
    .if [xdi].GLIDER.r4Shield != 0
      c2m pSign, $OfsCStr("Too short: back to the track"), xax
    .endif
    invoke WriteShadowText, xbx, pSign, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 110, 80)
  .elseif [xsi].Race.dState == RACE_RUN && [xsi].Race.r4Count < 3F800000h        ;1.0
    invoke SelectObject, xbx, [xsi].hHugeFont
    invoke WriteShadowText, xbx, $OfsCStr("Go"), addr Rct, DT_CENTER or DT_TOP, $RGB(150, 255, 170)
  .elseif [xdi].GLIDER.r4WrongWay > 3F800000h           ;3F800000h = 1.0: longer than one second
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, $OfsCStr("Wrong direction"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 110, 80)
  .elseif [xdi].GLIDER.r4Stun != 0
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke WriteShadowText, xbx, $OfsCStr("Hit by a pulse"), addr Rct, DT_CENTER or DT_TOP, $RGB(130, 230, 255)
  .elseif [xsi].Race.r4Message != 0
    invoke SelectObject, xbx, [xsi].hBigFont
    invoke FormatLapTime, addr cTime, [xdi].GLIDER.r4LastLap
    invoke wsprintf, addr cText, $OfsCStr("Lap %u:  %s"), [xdi].GLIDER.dLaps, addr cTime
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    Scaled 42
    add Rct.top, eax
    .if [xsi].Race.bRecord != FALSE
      invoke WriteShadowText, xbx, $OfsCStr("New best lap"), addr Rct, DT_CENTER or DT_TOP, $RGB(150, 255, 170)
    .elseif [xsi].Race.r4Delta != 0
      fld [xsi].Race.r4Delta
      fabs
      fmul r4Thousand
      fistp sdValue
      c2m pSign, $OfsCStr("+"), xax
      .if [xsi].Race.r4Delta > 80000000h                ;Negative
        c2m pSign, $OfsCStr("-"), xax
      .endif
      mov eax, sdValue
      xor edx, edx
      mov ecx, 1000                                     ;ms per second
      div ecx
      mov dFps, eax
      mov dTenth, edx
      invoke wsprintf, addr cText, $OfsCStr("%s%u.%03u"), pSign, dFps, dTenth
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
    .endif
  .elseif [xsi].Race.bPilot != FALSE
    invoke SelectObject, xbx, [xsi].hTextFont
    mov Rct.top, 12
    invoke WriteShadowText, xbx, $OfsCStr("The computer drives    F6: drive yourself"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
  .endif

  ;Keys, only at the start
  .if [xsi].Race.bPilot == FALSE && [xsi].Race.dState != RACE_DONE && [xdi].GLIDER.dLaps == 0 && [xsi].bPause == FALSE
    .if [xsi].Race.dState == RACE_COUNTDOWN || [xsi].Race.r4Count < 40C00000h  ;6.0
      mov eax, [xsi].Camera.dSizeY
      shr eax, 1
      Scaled 64                                         ;Two lines above the mark of the steering
      sub Rct.bottom, eax
      invoke SelectObject, xbx, [xsi].hTextFont
      SelectHint pHint, "Arrows or W A S D: drive    Space: slide    Ctrl or E: use the extra    Esc: pause    F2: restart    F11: full screen", \
                 "Left stick: steer    RT: accelerate    LT: brake    LB or RB: slide    A: use the extra    Start: pause"
      invoke WriteShadowText, xbx, pHint, \
                             addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
      .if [xsi].bPadText == FALSE
        Scaled 24
        add Rct.bottom, eax
        invoke WriteShadowText, xbx, $OfsCStr("Mouse: move to steer    Left button: accelerate    Right button: brake    Turn the wheel: use the extra    Press it: slide"), \
                               addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
      .endif
    .endif
  .endif
  invoke GdiFlush                                       ;The next picture is drawn without GDI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawResults
; Purpose:    Write the results of the race.
; Arguments:  None.
; Return:     Nothing.

.const
CStr szPilot0, "You"
CStr szPilot1, "Raven"
CStr szPilot2, "Comet"
CStr szPilot3, "Viper"
CStr szPilot4, "Nova"
CStr szPilot5, "Blitz"
PilotNames        POINTER   offset szPilot0, offset szPilot1, offset szPilot2, offset szPilot3, offset szPilot4, offset szPilot5
.code

Method Application.DrawResults, uses xbx xdi xsi
  local cText[128]:CHR, cTime[32]:CHR, Rct:RECT, dPlace:DWORD, dIndex:DWORD, dColor:DWORD, sdLeft:SDWORD, sdRight:SDWORD, pHint:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  mov Rct.left, 0
  mov eax, [xsi].Camera.dSizeX
  mov Rct.right, eax
  shr eax, 1
  mov sdLeft, eax
  mov sdRight, eax
  Scaled 190                                            ;Half of the table
  sub sdLeft, eax
  add sdRight, eax
  mov eax, [xsi].Camera.dSizeY
  mov Rct.bottom, eax
  shr eax, 3
  mov Rct.top, eax
  invoke SelectObject, xbx, [xsi].hHugeFont
  .if [xsi].Race.Player.dFinish == 1
    invoke WriteShadowText, xbx, $OfsCStr("Victory"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
  .else
    invoke wsprintf, addr cText, $OfsCStr("Place %u"), [xsi].Race.Player.dFinish
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
  .endif
  Scaled 126
  add Rct.top, eax
  invoke SelectObject, xbx, [xsi].hBigFont
  mov dPlace, 1
  .while dPlace <= RACE_GLIDERS
    lea xdi, [xsi].Race.Player
    mov dIndex, 0
    .while dIndex < RACE_GLIDERS
      mov eax, dPlace
      .break .if eax == [xdi].GLIDER.dPlace
      add xdi, sizeof GLIDER
      inc dIndex
    .endw
    .if dIndex < RACE_GLIDERS
      mov dColor, $RGB(255, 255, 255)
      .if dIndex == 0
        mov dColor, $RGB(255, 206, 70)
      .endif
      m2m Rct.left, sdLeft, eax
      m2m Rct.right, sdRight, eax
      mov eax, dIndex
      lea xcx, PilotNames
      mov xcx, [xcx + sizeof(POINTER)*xax]
      invoke wsprintf, addr cText, $OfsCStr("%u.  %s"), dPlace, xcx
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, dColor
      .if [xdi].GLIDER.dFinish != 0
        invoke FormatLapTime, addr cTime, [xdi].GLIDER.r4RaceTime
        invoke WriteShadowText, xbx, addr cTime, addr Rct, DT_RIGHT or DT_TOP, dColor
      .else
        invoke WriteShadowText, xbx, $OfsCStr("on the track"), addr Rct, DT_RIGHT or DT_TOP, $RGB(190, 190, 200)
      .endif
      Scaled 40
      add Rct.top, eax
    .endif
    inc dPlace
  .endw
  Scaled 16
  add Rct.top, eax
  mov Rct.left, 0
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  SelectHint pHint, "Enter or click: race again    Esc: menu", "A: race again    B: menu"
  .if [xsi].dKind == KIND_CUP
    SelectHint pHint, "Enter or click: points of the cup", "A: points of the cup"
  .endif
  invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawCup
; Purpose:    Write the points of the cup.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawCup, uses xbx xdi xsi
  local cText[128]:CHR, Rct:RECT, dPlace:DWORD, dIndex:DWORD, dColor:DWORD, sdLeft:SDWORD, sdRight:SDWORD, pHint:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  mov Rct.left, 0
  mov eax, [xsi].Camera.dSizeX
  mov Rct.right, eax
  shr eax, 1
  mov sdLeft, eax
  mov sdRight, eax
  Scaled 190                                            ;Half of the table
  sub sdLeft, eax
  add sdRight, eax
  mov eax, [xsi].Camera.dSizeY
  mov Rct.bottom, eax
  shr eax, 3
  mov Rct.top, eax
  invoke SelectObject, xbx, [xsi].hHugeFont
  SelectHint pHint, "Enter or click: next race", "A: next race"
  .if [xsi].dRound < TRACK_COUNT
    invoke wsprintf, addr cText, $OfsCStr("Cup, race %u of %u"), [xsi].dRound, TRACK_COUNT
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
  .else
    SelectHint pHint, "Enter or click: menu", "A: menu"
    .if $invoke(CupPlace, xsi, 0) == 1
      invoke WriteShadowText, xbx, $OfsCStr("The cup is yours"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
    .else
      invoke WriteShadowText, xbx, $OfsCStr("End of the cup"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 255, 255)
    .endif
  .endif
  Scaled 126
  add Rct.top, eax
  invoke SelectObject, xbx, [xsi].hBigFont
  mov dPlace, 1
  .while dPlace <= RACE_GLIDERS
    mov dIndex, 0
    .while dIndex < RACE_GLIDERS
      invoke CupPlace, xsi, dIndex
      .break .if eax == dPlace
      inc dIndex
    .endw
    .if dIndex < RACE_GLIDERS
      mov dColor, $RGB(255, 255, 255)
      .if dIndex == 0
        mov dColor, $RGB(255, 206, 70)
      .endif
      m2m Rct.left, sdLeft, eax
      m2m Rct.right, sdRight, eax
      mov eax, dIndex
      lea xcx, PilotNames
      mov xcx, [xcx + sizeof(POINTER)*xax]
      invoke wsprintf, addr cText, $OfsCStr("%u.  %s"), dPlace, xcx
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_TOP, dColor
      mov edi, dIndex
      invoke wsprintf, addr cText, $OfsCStr("%u"), [xsi + 4*xdi].$Obj(Application).dPoints
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, dColor
      Scaled 80
      sub Rct.right, eax
      invoke wsprintf, addr cText, $OfsCStr("+%u"), [xsi + 4*xdi].$Obj(Application).dGains
      invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(150, 200, 230)
      Scaled 40
      add Rct.top, eax
    .endif
    inc dPlace
  .endw
  Scaled 16
  add Rct.top, eax
  mov Rct.left, 0
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMenu
; Purpose:    Write the menu. DrawPicture has drawn the bar of the selected line.
; Arguments:  None.
; Return:     Nothing.

.const
CStr szKindFight, "Single race"
CStr szKindTime,  "Time trial"
CStr szKindCup,   "Cup"
CStr szLevel0,    "Easy"
CStr szLevel1,    "Medium"
CStr szLevel2,    "Hard"
CStr szRowStart,  "Start"
CStr szRowKind,   "Race"
CStr szRowTrack,  "Track"
CStr szRowLevel,  "Opponents"
CStr szRowSound,  "Sound"
CStr szRowExit,   "Exit"
CStr szNothing,   ""
KindNames         POINTER   offset szKindFight, offset szKindTime, offset szKindCup
LevelNames        POINTER   offset szLevel0, offset szLevel1, offset szLevel2
RowNames          POINTER   offset szRowStart, offset szRowKind, offset szRowTrack, offset szRowLevel
                  POINTER   offset szRowSound, offset szRowExit
.code

Method Application.DrawMenu, uses xbx xdi xsi
  local cTime[32]:CHR, Rct:RECT, dColor:DWORD, pLabel:POINTER, pValue:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  mov Rct.left, 0
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  mov eax, [xsi].Camera.dSizeY
  mov Rct.bottom, eax
  shr eax, 3
  mov Rct.top, eax
  invoke SelectObject, xbx, [xsi].hHugeFont
  invoke WriteShadowText, xbx, $OfsCStr("Hover3D"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 70)
  invoke SelectObject, xbx, [xsi].hBigFont
  xor edi, edi
  .while edi < ROW_COUNT
    lea xax, RowNames
    m2m pLabel, [xax + sizeof(POINTER)*xdi], xcx
    c2m pValue, offset szNothing, xax
    .if edi == ROW_KIND
      mov eax, [xsi].dKind
      lea xcx, KindNames
      m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
    .elseif edi == ROW_TRACK
      .if [xsi].dKind == KIND_CUP
        c2m pValue, $OfsCStr("all three"), xax
      .else
        lea xax, [xsi].Track.cName
        mov pValue, xax
      .endif
    .elseif edi == ROW_LEVEL
      .if [xsi].dKind == KIND_TIME
        c2m pLabel, $OfsCStr("Best lap"), xax
        c2m pValue, $OfsCStr("none"), xax
        .if [xsi].Race.r4Best != 0
          invoke FormatLapTime, addr cTime, [xsi].Race.r4Best
          lea xax, cTime
          mov pValue, xax
        .endif
      .else
        mov eax, [xsi].Race.dLevel
        lea xcx, LevelNames
        m2m pValue, [xcx + sizeof(POINTER)*xax], xdx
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
    Scaled 230
    sub Rct.left, eax
    add Rct.right, eax
    invoke WriteShadowText, xbx, pLabel, addr Rct, DT_LEFT or DT_TOP, dColor
    invoke WriteShadowText, xbx, pValue, addr Rct, DT_RIGHT or DT_TOP, dColor
    inc edi
  .endw
  mov Rct.left, 0
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, 12
  mov Rct.bottom, eax
  Scaled 34
  sub Rct.bottom, eax
  invoke SelectObject, xbx, [xsi].hTextFont
  SelectHint pLabel, "Up, down: choose    Left, right: change    Enter: go    Or click with the mouse", \
                     "Left stick or cross: choose and change    A: go    Start: race"
  invoke WriteShadowText, xbx, pLabel, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 236, 190)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMap
; Purpose:    Draw the track and the glider from above, north is up.
; Arguments:  None.
; Return:     Nothing.

MapPoint macro Source:req                               ;;Source -> D3Vector, result: sdX, sdY
  fld [Source].D3Vector.r4X
  fadd $CReal4(500.0)                                   ;;The track lies between -500 m and 500 m
  fmul r4Scale
  fistp sdX
  fld $CReal4(500.0)
  fsub [Source].D3Vector.r4Z
  fmul r4Scale
  fistp sdY
  mov eax, [xsi].dMargin
  add sdX, eax
  add sdY, eax
endm

.const
MapColors         DWORD     00FF4028h, 003C78F0h, 00F0B428h, 0034BE58h, 00B050E0h, 00F88020h   ;Red green blue
.code

Method Application.DrawMap, uses xbx xdi xsi
  local r4Scale:REAL4, sdX:SDWORD, sdY:SDWORD, dPass:DWORD, dSize:DWORD, dColor:DWORD

  SetObject xsi
  Scaled MAP_SIZE
  mov dSize, eax
  fild dSize
  fmul $CReal4(0.001)
  fstp r4Scale
  mov dPass, 0
  .while dPass < 2                                      ;First a dark border
    mov dSize, 5                                        ;Size of a point of the line
    mov dColor, 00302C30h                               ;Dark border
    .if dPass != 0
      mov dSize, 3
      mov dColor, 00F4F0E8h                             ;Light line
    .endif
    mov xbx, [xsi].Track.pSamples
    xor edi, edi
    .while edi < [xsi].Track.dSampleCount
      MapPoint xbx
      mov eax, dPass
      add sdX, eax
      add sdY, eax
      OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dSize, dSize, dColor
      add xbx, 3*sizeof(TRACKSAMPLE)
      add edi, 3
    .endw
    inc dPass
  .endw
  mov xbx, [xsi].Track.pSamples                         ;Start line
  MapPoint xbx
  sub sdX, 2
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, 9, 4, 0030C060h ;Start line, green
  mov eax, [xsi].Race.dGliders                          ;The other gliders
  dec eax
  mov dPass, eax
  .while dPass != 0
    imul ecx, dPass, sizeof GLIDER
    lea xbx, [xsi + xcx].$Obj(Application).Race.Player
    MapPoint xbx
    dec sdX
    dec sdY
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, 7, 7, 00201010h ;Dark border
    inc sdX
    inc sdY
    mov ecx, dPass
    lea xax, MapColors
    m2m dColor, DWORD ptr [xax + 4*xcx], edx
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, 5, 5, dColor
    dec dPass
  .endw
  .if [xsi].Race.bGhost != FALSE
    lea xbx, [xsi].Race.Ghost.Pos
    MapPoint xbx
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, 5, 5, 0050C0F0h ;Ghost, light blue
  .endif
  lea xbx, [xsi].Race.Player.Pos
  MapPoint xbx
  sub sdX, 2
  sub sdY, 2
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, 9, 9, 00201010h ;The player is larger
  inc sdX
  inc sdY
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, 7, 7, 00FF4028h ;Red
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPicture
; Purpose:    Draw the view of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPicture, uses xbx xdi xsi
  local qBegin:QWORD, qEnd:QWORD, dTint:DWORD, sdY:SDWORD, dWidth:DWORD, dHigh:DWORD, dColor:DWORD, sdLeft:SDWORD
  local pCam:$ObjPtr(D3RasterCamera), pLook:POINTER

  SetObject xsi
  invoke QueryPerformanceCounter, addr qBegin
  OCall [xsi].Race::HoverRace.PlaceCamera, addr [xsi].Camera, [xsi].r4Time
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
  mov eax, [xsi].Track.dTheme
  .if eax != [xsi].dLook                                ;Another landscape
    mov [xsi].dLook, eax
    imul eax, eax, sizeof SCENELOOK
    lea xcx, TrackLooks
    add xcx, xax
    mov pLook, xcx
    OCall [xsi].Light::SceneLight.SetLook, pLook
  .endif
  movss xmm0, [xsi].r4Clock
  addss xmm0, [xsi].r4Time
  movss [xsi].r4Clock, xmm0
  OCall xdi::D3RasterCamera.BeginScene
  OCall [xsi].Light::SceneLight.Prepare, pCam
  OCall [xsi].Race::HoverRace.Draw, pCam, addr [xsi].Light
  OCall [xsi].Track::HoverTrack.Draw, pCam, addr [xsi].Light
  OCall xdi::D3RasterCamera.EndScene
  OCall [xsi].Light::SceneLight.Draw, pCam, [xsi].r4Clock
  OCall [xsi].Track::HoverTrack.DrawLamps, pCam
  OCall [xsi].Race::HoverRace.DrawLights, pCam
  .if [xsi].Small.pPixels != NULL
    OCall [xsi].Light::SceneLight.Enlarge, addr [xsi].Small, addr [xsi].Camera
  .endif
  lea xdi, [xsi].Race.Player

  .if [xsi].bPause != FALSE || [xsi].dScreen != SCREEN_RACE
    OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00080818h ;Dark blue
  .else
    ;Red after a collision, green after a shield field
    fld [xdi].GLIDER.r4Hit
    fmul $CReal4(170.0)                                 ;Red, 0..255
    fistp dTint
    shl dTint, 16
    fld [xdi].GLIDER.r4Glow
    fmul $CReal4(70.0)                                  ;Green, 0..255
    fistp sdY
    mov eax, sdY
    shl eax, 8
    or dTint, eax
    .if [xsi].Race.dState == RACE_DONE
      OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00080818h ;Dark blue
    .elseif dTint != 0
      OCall [xsi].Camera::D3RasterCamera.Tint, FALSE, dTint
    .endif
  .endif

  .if [xsi].dScreen == SCREEN_MENU                      ;Bar of the selected line
    OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00040810h
    MenuLine [xsi].dRow
    mov sdY, eax
    Scaled 500                                          ;Size of the bar
    mov dWidth, eax
    Scaled 44
    mov dHigh, eax
    mov ecx, [xsi].Camera.dSizeX
    sub ecx, dWidth
    sar ecx, 1
    mov dColor, ecx
    OCall [xsi].Camera::D3RasterCamera.FillBox, dColor, sdY, dWidth, dHigh, 00283050h ;Blue
  .endif
  .if [xsi].dScreen != SCREEN_RACE
    jmp @@Text
  .endif

  ;Shield
  Scaled 14
  mov dHigh, eax
  Scaled 204
  mov dWidth, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, 16
  sub eax, dHigh
  mov sdY, eax
  mov eax, [xsi].dMargin
  sub eax, 2                                            ;Border of the bar
  mov sdLeft, eax
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdLeft, sdY, dWidth, dHigh, 00202028h ;Dark background of the bar
  mov dColor, 0040D0A0h                                 ;Green
  mov eax, [xdi].GLIDER.r4Shield                        ;Not negative: compare like integers
  .if eax < 41F00000h                                   ;30
    mov dColor, 00FF5038h                               ;Red
  .elseif eax < 42700000h                               ;60
    mov dColor, 00F0C040h                               ;Yellow
  .endif
  sub dWidth, 4
  sub dHigh, 4
  fild dWidth
  fmul [xdi].GLIDER.r4Shield
  fmul $CReal4(0.01)
  fistp dWidth
  .if dWidth != 0
    add sdY, 2
    OCall [xsi].Camera::D3RasterCamera.FillBox, [xsi].dMargin, sdY, dWidth, dHigh, dColor
  .endif

  ;Steering with the mouse: the pointer is hidden, a mark shows its place
  .if [xsi].bMouseHeld != FALSE
    Scaled 200                                          ;Length of the line
    mov dWidth, eax
    Scaled 4
    mov dHigh, eax
    mov eax, [xsi].Camera.dSizeY
    mov sdY, eax
    Scaled 28                                           ;Distance to the lower edge
    sub sdY, eax
    mov eax, [xsi].Camera.dSizeX
    sub eax, dWidth
    sar eax, 1
    mov sdLeft, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdLeft, sdY, dWidth, dHigh, 00606878h ;Gray
    ;sdLeft = middle + r4Turn*dWidth/2 - half of the mark
    fild dWidth
    fmul [xdi].GLIDER.r4Turn
    fmul $CReal4(0.5)
    fistp sdLeft
    mov eax, [xsi].Camera.dSizeX
    sar eax, 1
    add sdLeft, eax
    Scaled 8
    mov dWidth, eax
    sar eax, 1
    sub sdLeft, eax
    Scaled 16
    mov dHigh, eax
    Scaled 6                                            ;(16 - 4)/2: middle of the line
    sub sdY, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdLeft, sdY, dWidth, dHigh, 00FFCE46h ;Yellow
  .endif

  .if [xsi].bShowMap != FALSE
    OCall xsi.DrawMap
  .endif
@@Text:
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
  OCall xsi.AdaptSize
  OCall xsi.DrawInfo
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
  OCall [xsi].Models::SceneModels.Init, xsi
  invoke GlowMake
  OCall [xsi].Track::HoverTrack.Init, xsi

  ;Textures
  xor ebx, ebx
  .while ebx < TEX_COUNT
    lea xax, TextureNames
    mov xdi, [xax + sizeof(POINTER)*xbx]
    invoke LightTexture, xdi
    mov [xsi + sizeof(POINTER)*xbx].$Obj(Application).Track.pTextures, xax
    .if [xsi + sizeof(POINTER)*xbx].$Obj(Application).Track.pTextures == NULL || [xsi].Light.dReady == FALSE || [xsi].Models.pCorners == NULL
      invoke MessageBox, 0, $OfsCStr("A texture can not be loaded."), offset szAppTitle, MB_OK or MB_ICONERROR
      ExitMethod                                        ;No window: Run returns immediately
    .endif
    inc ebx
  .endw

  OCall xsi.LoadTrack
  .if eax == FALSE
    invoke MessageBox, 0, $OfsCStr("The track can not be loaded. See the notes in Track1.txt."), \
                       offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod
  .endif
  m2m [xsi].Models.pTexture, [xsi].Track.pTextures[TEX_METAL*sizeof(POINTER)], xax
  OCall [xsi].Race::HoverRace.Init, xsi, addr [xsi].Scene, addr [xsi].Track
  lea xax, [xsi].Models
  mov [xsi].Race.pModels, xax
  OCall [xsi].Pad::XInputPad.Init, xsi, -1              ;The first controller. Works without one too
  OCall [xsi].Sound::SoundMixer.Init, xsi, offset SoundTable, SND_COUNT  ;Silent without an audio device
  lea xax, [xsi].Sound
  mov [xsi].Race.pSound, xax
  mov [xsi].Race.pSound, NULL                           ;Silent menu
  OCall [xsi].Race::HoverRace.Restart
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter

  ;Window. Caption and menus have the colors of Windows
  invoke NeoCaptionFollow
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szHoverApp, offset szAppTitle, APPSTYLE, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CLIENT_WIDTH, CLIENT_HEIGHT, NULL, NULL, hInstance, pSelf
  OCall xsi.SetMenuCaption, TRUE
  OCall [xsi].Menu::NeoMenu.Init, xsi, [xsi].hWnd, 0, 0, NULL, NULL, 0
  invoke CheckMenuItem, [xsi].Menu.hMenu, IDM_MAP, MF_BYCOMMAND or MF_CHECKED
  invoke CheckMenuItem, [xsi].Menu.hMenu, IDM_SOUND, MF_BYCOMMAND or MF_CHECKED
  OCall xsi.ShowMenu
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT + NEO_CAPTION ;Now the DPI is known
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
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
; Method:     Application.IsDriving
; Purpose:    Find out if the player drives. Then the mouse steers.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method Application.IsDriving, uses xsi
  SetObject xsi
  xor eax, eax
  .if [xsi].dScreen == SCREEN_RACE && [xsi].bPause == FALSE && [xsi].Race.bPilot == FALSE && [xsi].Race.dState != RACE_DONE
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.HoldButton
; Purpose:    A mouse button is pressed while the player drives.
; Arguments:  Arg1: -> DWORD, gets TRUE.
; Return:     Nothing.

Method Application.HoldButton, uses xsi, pButton:POINTER
  SetObject xsi
  mov xax, pButton
  mov DWORD ptr [xax], TRUE
  invoke SetCapture, [xsi].hWnd                         ;The release comes to this window in any case
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FreeButton
; Purpose:    A mouse button was released: give the mouse free after the last one.
; Arguments:  None.
; Return:     Nothing.

Method Application.FreeButton, uses xsi
  SetObject xsi
  mov eax, [xsi].bGas
  or eax, [xsi].bBrake
  or eax, [xsi].bWheel
  .if eax == FALSE
    .if $invoke(GetCapture) == [xsi].hWnd
      invoke ReleaseCapture
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LoadTrack
; Purpose:    Load the track dTrack: Track1.txt ... in the folder of the EXE or, if missing, the resource.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method Application.LoadTrack, uses xbx xsi
  local cPath[MAX_PATH + 32]:CHR, cName[32]:CHR, hFile:HANDLE, dSize:DWORD, dRead:DWORD, dResult:DWORD, hRes:HANDLE

  SetObject xsi
  mov dResult, FALSE
  invoke GetModuleFileName, 0, addr cPath, MAX_PATH
  invoke PathRemoveFileSpec, addr cPath
  mov eax, [xsi].dTrack
  inc eax
  mov dSize, eax
  invoke wsprintf, addr cName, $OfsCStr("\Track%u.txt"), dSize
  invoke StrCat, addr cPath, addr cName
  invoke CreateFile, addr cPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0
  .if xax != INVALID_HANDLE_VALUE
    mov hFile, xax
    mov dSize, $32($invoke(GetFileSize, hFile, NULL))
    .if eax != 0 && eax < 65536                         ;Not empty and not a wrong file
      MemAlloc dSize
      .if xax != NULL
        mov xbx, xax
        mov dRead, 0
        invoke ReadFile, hFile, xbx, dSize, addr dRead, NULL
        OCall [xsi].Track::HoverTrack.LoadText, xbx, dRead
        mov dResult, eax
        MemFree xbx
      .endif
    .endif
    invoke CloseHandle, hFile
  .endif
  .if dResult == FALSE
    mov eax, [xsi].dTrack
    inc eax
    mov dSize, eax
    invoke wsprintf, addr cName, $OfsCStr("TRACK_%u"), dSize
    invoke FindResource, 0, addr cName, RT_RCDATA
    .if xax != 0
      mov hRes, xax
      mov dSize, $32($invoke(SizeofResource, 0, hRes))
      invoke LoadResource, 0, hRes
      invoke LockResource, xax
      mov xbx, xax
      OCall [xsi].Track::HoverTrack.LoadText, xbx, dSize
      mov dResult, eax
    .endif
  .endif
  mov eax, dResult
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
; Purpose:    Advance the race, draw a picture and show it.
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
  .if [xsi].Race.dState != RACE_DONE
    mov [xsi].dDoneTick, $32($invoke(GetTickCount))
  .endif
  OCall xsi.UpdateMouse
  .if [xsi].bPause != FALSE
    m2z [xsi].r4Time
    OCall xsi.StopLoops
    OCall [xsi].Pad::XInputPad.StopRumble
  .else
    OCall xsi.ReadKeys
    OCall [xsi].Race::HoverRace.Update, [xsi].r4Time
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
  local Dlg:$Obj(NeoAbout), hIcon:HICON, hAppMenu:HMENU, dNew:DWORD

  SetObject xsi
  m2m hAppMenu, [xsi].Menu.hMenu, xax
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
    xor eax, eax

  .elseif ax == IDM_RESTART
    .if [xsi].dScreen == SCREEN_MENU
      OCall xsi.SetRace, [xsi].dKind, [xsi].dTrack, [xsi].Race.dLevel
    .elseif [xsi].dScreen == SCREEN_RACE
      OCall [xsi].Race::HoverRace.Restart
      .if [xsi].bPause != FALSE
        CheckOption bPause, IDM_PAUSE
      .endif
    .endif
    xor eax, eax

  .elseif ax == IDM_PAUSE
    .if [xsi].dScreen == SCREEN_RACE
      CheckOption bPause, IDM_PAUSE
    .endif
    xor eax, eax

  .elseif ax == IDM_MENU
    OCall xsi.ShowMenu
    xor eax, eax

  .elseif ax == IDM_NEXT
    OCall xsi.NextRace
    xor eax, eax

  .elseif ax == IDM_PILOT
    .if [xsi].dScreen == SCREEN_RACE
      CheckOption Race.bPilot, IDM_PILOT
    .endif
    xor eax, eax

  .elseif ax == IDM_SOUND
    CheckOption bSoundOn, IDM_SOUND
    OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
    xor eax, eax

  .elseif ax >= IDM_KIND && ax <= IDM_KIND_LAST
    movzx eax, ax
    sub eax, IDM_KIND
    mov dNew, eax
    OCall xsi.SetRace, dNew, [xsi].dTrack, [xsi].Race.dLevel
    xor eax, eax

  .elseif ax >= IDM_LEVEL && ax <= IDM_LEVEL_LAST
    movzx eax, ax
    sub eax, IDM_LEVEL
    mov dNew, eax
    OCall xsi.SetRace, [xsi].dKind, [xsi].dTrack, dNew
    xor eax, eax

  .elseif ax >= IDM_TRACK && ax <= IDM_TRACK_LAST
    movzx eax, ax
    sub eax, IDM_TRACK
    mov dNew, eax
    .if [xsi].dKind == KIND_CUP                         ;One track is no cup
      mov [xsi].dKind, KIND_FIGHT
    .endif
    OCall xsi.SetRace, [xsi].dKind, dNew, [xsi].Race.dLevel
    xor eax, eax

  .elseif ax == IDM_MAP
    CheckOption bShowMap, IDM_MAP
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
  movzx eax, BYTE ptr wParam
  mov [xsi + xax].$Obj(Application).bKeys, TRUE
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  .if eax == "A" && [xsi].bPadText != FALSE             ;The text on the screen names A: the key does it too
    mov ecx, DWORD ptr lParam
    .if !(ecx & 40000000h)                              ;Not a repetition
      .if [xsi].dScreen == SCREEN_MENU || [xsi].dScreen == SCREEN_CUP
        mov eax, VK_RETURN
      .elseif [xsi].bPause != FALSE
        mov eax, VK_ESCAPE
      .elseif [xsi].Race.dState == RACE_DONE
        mov eax, VK_RETURN
      .endif
      .if eax != "A"
        mov [xsi + "A"].$Obj(Application).bKeys, FALSE  ;It does not steer
      .endif
    .endif
  .endif
  .if [xsi].dScreen == SCREEN_MENU
    .if eax == VK_UP || eax == "W"
      mov ecx, [xsi].dRow
      .if ecx == 0
        mov ecx, ROW_COUNT
      .endif
      dec ecx
      mov [xsi].dRow, ecx
      OCall [xsi].Sound::SoundMixer.Play, SND_SELECT, $CReal4(0.4), $CReal4(0.0), $CReal4(1.0)
      jmp @@Exit
    .elseif eax == VK_DOWN || eax == "S"
      mov ecx, [xsi].dRow
      inc ecx
      .if ecx == ROW_COUNT
        xor ecx, ecx
      .endif
      mov [xsi].dRow, ecx
      OCall [xsi].Sound::SoundMixer.Play, SND_SELECT, $CReal4(0.4), $CReal4(0.0), $CReal4(1.0)
      jmp @@Exit
    .elseif eax == VK_LEFT || eax == "A"
      OCall xsi.ChangeRow, -1
      jmp @@Exit
    .elseif eax == VK_RIGHT || eax == "D"
      OCall xsi.ChangeRow, 1
      jmp @@Exit
    .elseif eax == VK_ESCAPE
      jmp @@Exit
    .elseif eax == VK_RETURN
      mov ecx, DWORD ptr lParam
      .if !(ecx & 40000000h)                            ;Not a repetition
        .if [xsi].dRow == ROW_START
          invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_RESTART, 0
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
    xor ebx, ebx
    .if eax == "M"
      mov ebx, IDM_MAP
    .elseif eax == VK_F2
      mov ebx, IDM_RESTART
    .elseif eax == VK_F3
      mov ebx, IDM_INFO
    .elseif eax == VK_F4
      mov ebx, IDM_SOUND
    .elseif eax == VK_CONTROL || eax == "E"
      .if [xsi].Race.bPilot == FALSE && [xsi].bPause == FALSE && [xsi].Race.dState == RACE_RUN
        mov [xsi].Race.Player.bUse, TRUE
      .endif
    .elseif eax == VK_RETURN
      .if [xsi].bPause != FALSE
        mov ebx, IDM_MENU
      .elseif [xsi].Race.dState == RACE_DONE
        mov ebx, IDM_NEXT
      .endif
    .elseif eax == VK_F6
      mov ebx, IDM_PILOT
    .elseif eax == VK_F11
      mov ebx, IDM_FULL_SCREEN
    .elseif eax == VK_ESCAPE
      mov ebx, IDM_PAUSE
      .if [xsi].Race.dState == RACE_DONE && [xsi].dKind != KIND_CUP
        mov ebx, IDM_MENU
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
; Purpose:    Event procedure for WM_LBUTTONDOWN message: choose a line of the menu, go on or accelerate.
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
  .if [xsi].dScreen == SCREEN_MENU
    OCall xsi.RowAt, lParam
    .if eax != -1
      mov [xsi].dRow, eax
      OCall xsi.PadKey, VK_RETURN                       ;The same as the key
    .endif
  .elseif [xsi].dScreen == SCREEN_CUP
    OCall xsi.PadKey, VK_RETURN
  .elseif [xsi].bPause != FALSE
    OCall xsi.PadKey, VK_ESCAPE
  .elseif [xsi].Race.dState == RACE_DONE
    invoke GetTickCount                                 ;The player may still be driving
    sub eax, [xsi].dDoneTick
    .if eax > CLICK_WAIT
      OCall xsi.PadKey, VK_RETURN
    .endif
  .elseif $32($OCall(xsi.IsDriving)) != FALSE
    lea xax, [xsi].bGas
    OCall xsi.HoldButton, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnLButtonUp
; Purpose:    Event procedure for WM_LBUTTONUP message: do not accelerate any more.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnLButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bGas, FALSE
  OCall xsi.FreeButton
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMButton
; Purpose:    Event procedure for WM_MBUTTONDOWN message: slide.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.IsInPicture, lParam)) != FALSE
    .if $32($OCall(xsi.IsDriving)) != FALSE
      mov [xsi].bPadUsed, FALSE                         ;The texts name the keys again
      lea xax, [xsi].bWheel
      OCall xsi.HoldButton, xax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMButtonUp
; Purpose:    Event procedure for WM_MBUTTONUP message: stop sliding.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnMButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bWheel, FALSE
  OCall xsi.FreeButton
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message: select a line of the menu or steer.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.
; Note:       The message also comes without a movement, for example after a change of the window.

Method Application.OnMouseMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx eax, SWORD ptr lParam[0]
  movsx ecx, SWORD ptr lParam[2]
  .if eax != [xsi].sdMouseX || ecx != [xsi].sdMouseY
    mov [xsi].sdMouseX, eax
    mov [xsi].sdMouseY, ecx
    .if [xsi].dScreen == SCREEN_MENU
      OCall xsi.RowAt, lParam                           ;-1 in the caption too
      .if eax != -1
        mov [xsi].dRow, eax
      .endif
    .elseif [xsi].bMouse == FALSE && $32($OCall(xsi.IsDriving)) != FALSE
      .if $32($OCall(xsi.IsInPicture, lParam)) == FALSE ;In the caption: no steering
        m2m [xsi].sdRestX, [xsi].sdMouseX, eax
        m2m [xsi].sdRestY, [xsi].sdMouseY, eax
      .endif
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
; Method:     Application.OnRButton
; Purpose:    Event procedure for WM_RBUTTONDOWN message: brake.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.IsInPicture, lParam)) != FALSE
    .if $32($OCall(xsi.IsDriving)) != FALSE
      mov [xsi].bPadUsed, FALSE                         ;The texts name the keys again
      lea xax, [xsi].bBrake
      OCall xsi.HoldButton, xax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message: stop braking.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bBrake, FALSE
  OCall xsi.FreeButton
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message: no arrow as long as the mouse steers.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor is set.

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
; Method:     Application.OnWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message: use the extra.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].bPause == FALSE && [xsi].Race.dState == RACE_RUN
    .if $32($OCall(xsi.IsDriving)) != FALSE
      mov [xsi].bPadUsed, FALSE                         ;The texts name the keys again
      mov [xsi].Race.Player.bUse, TRUE
    .endif
  .endif
  xor eax, eax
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
  .if [xsi].bMouse != FALSE && [xsi].bActive != FALSE
    mov ebx, $32($OCall(xsi.IsDriving))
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
; Method:     Application.ReadKeys
; Purpose:    Set the inputs of the glider.
; Arguments:  None.
; Return:     Nothing.

KeyDown macro Key1:req, Key2:req
  xor eax, eax
  .if [xsi].bKeys[Key1] != FALSE || [xsi].bKeys[Key2] != FALSE
    inc eax
  .endif
endm

Method Application.ReadKeys, uses xbx xsi
  local r4Wheel:REAL4

  SetObject xsi
  ;Mouse: distance of the pointer from the middle of the picture, left -1 .. right 1
  m2z r4Wheel
  .if [xsi].bMouse != FALSE
    mov eax, [xsi].sdMouseX
    mov ecx, [xsi].Camera.dSizeX
    shr ecx, 1
    sub eax, ecx
    mov ebx, eax                                        ;Sign
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    cvtsi2ss xmm0, eax
    cvtsi2ss xmm1, [xsi].Camera.dSizeY
    mulss xmm1, $CReal4(0.45)                           ;Full effect at 45 % of the picture height
    divss xmm0, xmm1
    subss xmm0, $CReal4(0.03)                           ;Nothing happens in the middle
    xorps xmm1, xmm1
    maxss xmm0, xmm1
    minss xmm0, r4TkOne
    movss xmm1, xmm0                                    ;Fine near the middle: (v + v^2)/2
    mulss xmm1, xmm0
    addss xmm0, xmm1
    mulss xmm0, $CReal4(0.5)
    .if SDWORD ptr ebx < 0
      mulss xmm0, $CReal4(-1.0)
    .endif
    movss r4Wheel, xmm0
  .endif
  KeyDown VK_RIGHT, "D"
  mov ebx, eax
  KeyDown VK_LEFT, "A"
  sub ebx, eax
  xor eax, eax
  .if [xsi].bPad != FALSE
    PadInput
  .endif
  or eax, ebx
  .if eax != 0                                          ;A key or the controller: the mouse has to move again
    mov [xsi].bMouse, FALSE
    m2m [xsi].sdRestX, [xsi].sdMouseX, eax
    m2m [xsi].sdRestY, [xsi].sdMouseY, eax
    m2z r4Wheel
  .endif
  cvtsi2ss xmm0, ebx
  addss xmm0, r4Wheel
  KeyDown VK_UP, "W"
  cvtsi2ss xmm1, eax
  KeyDown VK_DOWN, "S"
  cvtsi2ss xmm2, eax
  KeyDown VK_SPACE, VK_SPACE
  mov [xsi].Race.Player.bSlide, eax
  .if [xsi].bGas != FALSE
    movss xmm1, r4TkOne
  .endif
  .if [xsi].bBrake != FALSE
    movss xmm2, r4TkOne
  .endif
  .if [xsi].bWheel != FALSE
    mov [xsi].Race.Player.bSlide, TRUE
  .endif
  .if [xsi].bPad != FALSE                               ;Keyboard and controller work together
    addss xmm0, [xsi].Pad.State.r4LX
    mov ecx, [xsi].Pad.State.dButtons
    .if ecx & XINPUT_GAMEPAD_DPAD_RIGHT
      addss xmm0, r4TkOne
    .endif
    .if ecx & XINPUT_GAMEPAD_DPAD_LEFT
      subss xmm0, r4TkOne
    .endif
    minss xmm0, r4TkOne
    maxss xmm0, $CReal4(-1.0)
    maxss xmm1, [xsi].Pad.State.r4RT
    maxss xmm2, [xsi].Pad.State.r4LT
    .if ecx & (XINPUT_GAMEPAD_LEFT_SHOULDER or XINPUT_GAMEPAD_RIGHT_SHOULDER)
      mov [xsi].Race.Player.bSlide, TRUE
    .endif
  .endif
  movss [xsi].Race.Player.r4Turn, xmm0
  movss [xsi].Race.Player.r4Gas, xmm1
  movss [xsi].Race.Player.r4Brake, xmm2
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

StickSide macro Bit1:req, Bit2:req           ;;Bit1: positive side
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
  .if dScreenNow == SCREEN_MENU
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
    .elseif dButton & XINPUT_GAMEPAD_START
      mov ebx, VK_F2
    .endif
  .elseif [xsi].bPause != FALSE
    .if dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_START)
      mov ebx, VK_ESCAPE
    .elseif dButton & XINPUT_GAMEPAD_B
      mov ebx, VK_RETURN
    .elseif dButton & XINPUT_GAMEPAD_Y
      mov ebx, VK_F2
    .endif
  .elseif dScreenNow == SCREEN_CUP || [xsi].Race.dState == RACE_DONE
    .if dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_START)
      mov ebx, VK_RETURN
    .elseif dButton & XINPUT_GAMEPAD_B
      mov ebx, VK_ESCAPE
    .endif
  .else
    .if dButton & XINPUT_GAMEPAD_START
      mov ebx, VK_ESCAPE
    .elseif dButton & (XINPUT_GAMEPAD_A or XINPUT_GAMEPAD_X)
      mov ebx, "E"
    .endif
  .endif
  .if ebx != 0
    OCall xsi.PadKey, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RowAt
; Purpose:    Find the line of the menu at a place.
; Arguments:  Arg1: Place in the window, lParam of the mouse messages.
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
  Scaled 250                                            ;Half of the bar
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
    Scaled 44                                           ;Height of the bar
    .if ecx < eax                                       ;Not signed: false above the line too
      mov eax, edi
      ExitMethod
    .endif
    inc edi
  .endw
  mov eax, -1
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
    m2m [xsi].r4Part, r4TkOne, eax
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
; Method:     Application.ShakePad
; Purpose:    Vibration of the game controller after hits, a crash, a boost or a pulse.
; Arguments:  None.
; Return:     Nothing.

PadRisen macro Item:req, Heavy:req, Light:req           ;;Not negative: compare like integers
  mov eax, [xsi].Race.Player.r4&Item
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
  .if [xsi].bPad != FALSE && [xsi].dScreen == SCREEN_RACE && [xsi].Race.bPilot == FALSE && [xsi].Race.dState == RACE_RUN
    mov bShake, TRUE
  .endif
  PadRisen Hit, 0.7, 0.5
  PadRisen Dead, 2.0, 1.2
  PadRisen Boost, 0.25, 0.5
  PadRisen Stun, 0.8, 0.8
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ReleaseKeys
; Purpose:    Forget all pressed keys and stop the vibration. No picture may come for a while.
; Arguments:  None.
; Return:     Nothing.

Method Application.ReleaseKeys, uses xsi
  SetObject xsi
  invoke MemZero, addr [xsi].bKeys, 256                 ;256 = size of bKeys
  m2z [xsi].bGas
  m2z [xsi].bBrake
  m2z [xsi].bWheel
  OCall [xsi].Pad::XInputPad.StopRumble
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
; Procedure:  CupPlace
; Purpose:    Get the place of a glider in the cup. With the same points the last race decides.
; Arguments:  Arg1: -> Application object.
;             Arg2: Number of the glider.
; Return:     eax = 1..RACE_GLIDERS.

CupPlace proc uses xbx xdi xsi, pApp:POINTER, dNumber:DWORD
  local dResult:DWORD, dSum:DWORD, dLast:DWORD

  mov xsi, pApp
  mov eax, dNumber
  m2m dSum, [xsi + 4*xax].$Obj(Application).dPoints, ecx
  m2m dLast, [xsi + 4*xax].$Obj(Application).dGains, ecx
  mov dResult, 1
  xor ebx, ebx
  .while ebx < RACE_GLIDERS
    mov eax, [xsi + 4*xbx].$Obj(Application).dPoints
    mov ecx, [xsi + 4*xbx].$Obj(Application).dGains
    .if eax > dSum
      inc dResult
    .elseif eax == dSum && ecx > dLast
      inc dResult
    .endif
    inc ebx
  .endw
  mov eax, dResult
  ret
CupPlace endp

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
  local dNew:DWORD

  SetObject xsi
  .if [xsi].dRow == ROW_KIND
    NextValue [xsi].dKind, KIND_COUNT
    mov [xsi].dKind, eax
    OCall xsi.ShowChecks
  .elseif [xsi].dRow == ROW_TRACK
    .if [xsi].dKind == KIND_CUP
      ExitMethod
    .endif
    NextValue [xsi].dTrack, TRACK_COUNT
    mov dNew, eax
    OCall xsi.ChooseTrack, dNew
    OCall [xsi].Race::HoverRace.Restart
    OCall xsi.ShowChecks
  .elseif [xsi].dRow == ROW_LEVEL
    .if [xsi].dKind == KIND_TIME
      ExitMethod
    .endif
    NextValue [xsi].Race.dLevel, 3
    mov [xsi].Race.dLevel, eax
    OCall xsi.ShowChecks
  .elseif [xsi].dRow == ROW_SOUND
    invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_SOUND, 0
  .else
    ExitMethod
  .endif
  OCall [xsi].Sound::SoundMixer.Play, SND_SELECT, $CReal4(0.4), $CReal4(0.0), $CReal4(1.2)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ChooseTrack
; Purpose:    Load another track with its best time and its ghost.
; Arguments:  Arg1: Number of the track, 0..TRACK_COUNT - 1.
; Return:     Nothing.

Method Application.ChooseTrack, uses xsi, dNumber:DWORD
  SetObject xsi
  mov eax, dNumber
  .if eax != [xsi].dTrack
    mov [xsi].dTrack, eax
    OCall xsi.LoadTrack
    OCall [xsi].Race::HoverRace.ChangeTrack
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextRace
; Purpose:    Go on after a race: points of the cup, next track or the same race again.
; Arguments:  None.
; Return:     Nothing.

.const
CupPoints         DWORD     10, 6, 4, 3, 2, 1           ;Points for the places 1 to 6
.code

Method Application.NextRace, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].dScreen == SCREEN_CUP
    .if [xsi].dRound >= TRACK_COUNT
      OCall xsi.ShowMenu
    .else
      OCall xsi.ChooseTrack, [xsi].dRound
      OCall xsi.StartRace
    .endif
  .elseif [xsi].dScreen == SCREEN_RACE && [xsi].Race.dState == RACE_DONE
    .if [xsi].dKind != KIND_CUP
      OCall xsi.StartRace
    .else
      ;Who still drives gets the points of the place at this time
      lea xdi, [xsi].Race.Player
      xor ebx, ebx
      .while ebx < RACE_GLIDERS
        mov eax, [xdi].GLIDER.dPlace
        dec eax
        lea xcx, CupPoints
        mov eax, DWORD ptr [xcx + 4*xax]
        mov [xsi + 4*xbx].$Obj(Application).dGains, eax
        add [xsi + 4*xbx].$Obj(Application).dPoints, eax
        add xdi, sizeof GLIDER
        inc ebx
      .endw
      inc [xsi].dRound
      mov [xsi].dScreen, SCREEN_CUP
      mov [xsi].Race.pSound, NULL
      OCall xsi.StopLoops
      .if [xsi].dRound == TRACK_COUNT && $invoke(CupPlace, xsi, 0) == 1
        OCall [xsi].Sound::SoundMixer.Play, SND_RECORD, $CReal4(0.7), $CReal4(0.0), $CReal4(1.0)
      .else
        OCall [xsi].Sound::SoundMixer.Play, SND_LAP, $CReal4(0.5), $CReal4(0.0), $CReal4(1.0)
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetRace
; Purpose:    Choose the kind of the race and start it.
; Arguments:  Arg1: KIND_xxx.
;             Arg2: Number of the track. The cup begins always with the first one.
;             Arg3: Difficulty 0..2.
; Return:     Nothing.

Method Application.SetRace, uses xsi, dKind:DWORD, dTrack:DWORD, dLevel:DWORD
  SetObject xsi
  m2m [xsi].dKind, dKind, eax
  m2m [xsi].Race.dLevel, dLevel, eax
  .if dKind == KIND_CUP
    mov dTrack, 0
    mov [xsi].dRound, 0
    invoke MemZero, addr [xsi].dPoints, 4*RACE_GLIDERS
  .endif
  OCall xsi.ChooseTrack, dTrack
  OCall xsi.StartRace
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
  mov eax, [xsi].dKind
  add eax, IDM_KIND
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_KIND, IDM_KIND_LAST, dItem, MF_BYCOMMAND
  mov eax, [xsi].Race.dLevel
  add eax, IDM_LEVEL
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_LEVEL, IDM_LEVEL_LAST, dItem, MF_BYCOMMAND
  mov eax, [xsi].dTrack
  add eax, IDM_TRACK
  mov dItem, eax
  invoke CheckMenuRadioItem, xbx, IDM_TRACK, IDM_TRACK_LAST, dItem, MF_BYCOMMAND
  mov eax, [xsi].bPause
  shl eax, 3                                            ;MF_CHECKED = 8
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_PAUSE, dItem
  xor eax, eax
  .if [xsi].dScreen == SCREEN_RACE && [xsi].Race.bPilot != FALSE
    mov eax, MF_CHECKED
  .endif
  mov dItem, eax
  invoke CheckMenuItem, xbx, IDM_PILOT, dItem
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowMenu
; Purpose:    Show the menu. The computer drives in the background.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowMenu, uses xsi
  SetObject xsi
  mov [xsi].dScreen, SCREEN_MENU
  mov [xsi].dRow, ROW_START
  mov [xsi].bPause, FALSE
  mov [xsi].Race.dMode, RACE_MODE_FIGHT
  mov [xsi].Race.bPilot, TRUE
  mov [xsi].Race.pSound, NULL
  OCall xsi.StopLoops
  OCall [xsi].Race::HoverRace.Restart
  OCall xsi.ShowChecks
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StartRace
; Purpose:    Start a race on the loaded track.
; Arguments:  None.
; Return:     Nothing.

Method Application.StartRace, uses xsi
  SetObject xsi
  mov [xsi].bMouse, FALSE                               ;Straight on until the mouse is moved
  m2m [xsi].sdRestX, [xsi].sdMouseX, eax
  m2m [xsi].sdRestY, [xsi].sdMouseY, eax
  mov [xsi].dScreen, SCREEN_RACE
  mov [xsi].bPause, FALSE
  mov [xsi].Race.bPilot, FALSE
  mov [xsi].Race.dMode, RACE_MODE_FIGHT
  .if [xsi].dKind == KIND_TIME
    mov [xsi].Race.dMode, RACE_MODE_TIME
  .endif
  lea xax, [xsi].Sound
  mov [xsi].Race.pSound, xax
  OCall [xsi].Race::HoverRace.Restart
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
  c2m WC.lpszClassName, offset szHoverApp, xax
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

