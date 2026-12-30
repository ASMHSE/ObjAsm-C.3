; ==================================================================================================
; Title:      Maze3D_Main.inc
; Author:     G. Friedrich
; Version:    See Maze3D.asm
; Purpose:    ObjAsm Maze3D Application.
; ==================================================================================================


CLSSTYLE            equ   0
APPSTYLE            equ   WS_OVERLAPPEDWINDOW or WS_CLIPCHILDREN
APPEXSTYLE          equ   WS_EX_LEFT or WS_EX_APPWINDOW

CLIENT_WIDTH        equ   1280                          ;Sizes in pixels at 96 DPI
CLIENT_HEIGHT       equ   720
MIN_WIDTH           equ   480                           ;Smallest window
MIN_HEIGHT          equ   360
MAP_CELL            equ   7                             ;Size of a map cell. All sizes: pixels at a picture height of 720
MAP_LEFT            equ   12                            ;Distance to the edge
MAP_FULL_CELL       equ   12                            ;The same for the map of the whole level
MAP_FULL_SIZE       equ   480                           ;Its longest side, a large level gets smaller cells
MAP_FULL_ROW        equ   20                            ;Height of a line of the legend
MAP_LEGEND_WIDTH    equ   372
MAP_LEGEND_HEIGHT   equ   3*MAP_FULL_ROW + 10           ;3 lines, 10 = distance to the map and to the edge
HINT_SECONDS        equ   12                            ;So long the keys are shown
LEVEL_COUNT         equ   4

;Colors of the map, 00RRGGBBh
MAP_COL_BACK        equ   00101010h                     ;Walls of the whole level, nearly black
MAP_COL_FLOOR       equ   00585048h                     ;Gray
MAP_COL_UNSEEN      equ   0030302Ch                     ;Dark gray: not explored
MAP_COL_STEP        equ   000E0E0Eh                     ;Higher floors are brighter: red, green and blue
MAP_COL_LAMP        equ   00908050h                     ;Yellow
MAP_COL_DOOR        equ   003C98C0h                     ;Blue
MAP_COL_LOCKED      equ   00B048B0h                     ;Dark violet
MAP_COL_SECRET      equ   0020E0D8h                     ;Turquoise
MAP_COL_EXIT        equ   0040E080h                     ;Green
MAP_COL_CRYSTAL     equ   00FFC040h                     ;Gold
MAP_COL_MEDKIT      equ   00FFFFFFh                     ;White
MAP_COL_AMMO        equ   0098B060h                     ;Olive
MAP_COL_KEY         equ   00FF50FFh                     ;Violet
MAP_COL_WEAPON      equ   0060C0FFh                     ;Light blue
MAP_COL_GUARD       equ   00FF3020h                     ;Red
MAP_COL_DOG         equ   00FFA0A0h                     ;Pink
MAP_COL_HEAVY       equ   00FF8000h                     ;Orange
MAP_COL_BOSS        equ   00FF0080h                     ;Purple
MAP_COL_PLAYER      equ   00FFFF30h                     ;Yellow, only on the map of the whole level

MENU_NONE           equ   0                             ;The game runs
MENU_TITLE          equ   1
MENU_PAUSE          equ   2
MENU_LOAD           equ   3
MENU_SAVE           equ   4
MENU_SCORES         equ   5
MENU_NAME           equ   6                             ;Name for the high scores
CLICK_WAIT          equ   1000                          ;A click acts so long after the end of the game [ms]
MENU_ROW            equ   40                            ;Height of a row
MENU_HEAD           equ   64                            ;Height of the heading
SCORE_ROW           equ   22                            ;Height of a line of the high scores
SCORE_COUNT         equ   10
NAME_CHARS          equ   16
SLOT_CHARS          equ   100                           ;Longest text of a saved game
BOSS_BAR_HEIGHT     equ   8

MAZESCORE struc
  cName         CHR       NAME_CHARS + 4 dup(?)
  dScore        DWORD     ?                             ;0 = empty
  dLevel        DWORD     ?
  dSeconds      DWORD     ?
MAZESCORE ends

;File with the high scores
MAZESCORES struc
  dMagic        DWORD     ?
  dFileSize     DWORD     ?
  dCheck        DWORD     ?
  Entries       MAZESCORE SCORE_COUNT dup({})
MAZESCORES ends

CStr szMazeApp, "OAC_Maze3D"

Object Application, ApplicationID, NeoApp               ;Window with the menu in its caption
  StaticMethod      AdaptSize
  StaticMethod      SetPart,      REAL4
  StaticMethod      CaptureMouse, DWORD
  StaticMethod      CloseMenu
  RedefineMethod    Done
  StaticMethod      DrawInfo
  StaticMethod      DrawLegend
  StaticMethod      DrawBossBar
  StaticMethod      DrawKey,      SDWORD, SDWORD
  StaticMethod      DrawMap
  StaticMethod      DrawMenu
  StaticMethod      DrawPicture
  StaticMethod      DrawResult
  StaticMethod      EndGame
  RedefineMethod    Init
  StaticMethod      IsInPicture,  LPARAM
  StaticMethod      LoadGame,     DWORD
  StaticMethod      LoadLevel
  StaticMethod      MakeFonts
  StaticMethod      MapCell
  StaticMethod      MenuBack
  StaticMethod      MenuChoose
  StaticMethod      MenuKey,      DWORD
  StaticMethod      MenuRowAt,    LPARAM
  StaticMethod      MenuRows
  StaticMethod      NameKey,      DWORD
  StaticMethod      NextGame
  StaticMethod      MovePlayer
  StaticMethod      NextPicture
  RedefineMethod    Layout
  RedefineMethod    OnActivate,   WPARAM, LPARAM
  RedefineMethod    OnDpiChanged, WPARAM, LPARAM
  RedefineMethod    OnIdle,       XWORD
  RedefineMethod    OnNeoCapColor, WPARAM, LPARAM
  RedefineMethod    OnSysCommand, WPARAM, LPARAM
  RedefineMethod    Paint,        PRECT
  StaticMethod      OpenLevel,    DWORD
  StaticMethod      OpenMenu,     DWORD
  StaticMethod      PadKey,       DWORD
  StaticMethod      ReadPad
  StaticMethod      ReadScores
  StaticMethod      ReadSlots
  StaticMethod      ReleaseKeys
  StaticMethod      Restart
  StaticMethod      SaveGame,     DWORD
  StaticMethod      ShakePad
  StaticMethod      ShowPicture,  HDC
  StaticMethod      ShowTitle
  StaticMethod      Startup
  StaticMethod      StoreScore
  StaticMethod      ToggleFullScreen
  StaticMethod      Turn,         SDWORD, SDWORD

  VirtualEvent      OnCaptureLost, WM_CAPTURECHANGED
  VirtualEvent      OnChar,       WM_CHAR
  VirtualEvent      OnCommand,    WM_COMMAND
  VirtualEvent      OnEnterMenu,  WM_ENTERMENULOOP
  VirtualEvent      OnGetMinMaxInfo, WM_GETMINMAXINFO
  VirtualEvent      OnInput,      WM_INPUT
  VirtualEvent      OnKeyDown,    WM_KEYDOWN
  VirtualEvent      OnKeyUp,      WM_KEYUP
  VirtualEvent      OnLButton,    WM_LBUTTONDOWN
  VirtualEvent      OnLButtonUp,  WM_LBUTTONUP
  VirtualEvent      OnMouseMove,  WM_MOUSEMOVE
  VirtualEvent      OnRButton,    WM_RBUTTONDOWN
  VirtualEvent      OnSetCursor,  WM_SETCURSOR
  VirtualEvent      OnSysKeyDown, WM_SYSKEYDOWN
  VirtualEvent      OnSysKeyUp,   WM_SYSKEYUP
  VirtualEvent      OnWheel,      WM_MOUSEWHEEL

  Embed     Menu,   NeoMenu
  Embed     Scene,  D3Scene                             ;D3Engine objects of the game
  Embed     Camera, D3RasterCamera
  Embed     Small,  D3RasterCamera                      ;Smaller picture for slow processors, see AdaptSize
  Embed     Light,  SceneLight                          ;Reflections and smooth edges
  Embed     Models, SceneModels                         ;Robots, weapons and items
  Embed     Level,  MazeLevel
  Embed     Sound,  SoundMixer
  Embed     Game,   MazeGame
  Embed     Pad,    XInputPad                           ;Game controller

  DefineVariable    r4PosX,       REAL4,    1.5         ;Player. These 5 are a MAZEPOSE
  DefineVariable    r4PosY,       REAL4,    0.55        ;Height of the eye
  DefineVariable    r4PosZ,       REAL4,    1.5
  DefineVariable    r4Yaw,        REAL4,    0.0         ;0 = north, positive to the right [rad]
  DefineVariable    r4Pitch,      REAL4,    0.0         ;Positive up [rad]
  DefineVariable    r4SpeedX,     REAL4,    0.0         ;[cells/s]
  DefineVariable    r4SpeedZ,     REAL4,    0.0
  DefineVariable    r4StepPhase,  REAL4,    0.0         ;Up and down while walking
  DefineVariable    r4Feet,       REAL4,    0.0         ;Height of the feet
  DefineVariable    r4Falling,    REAL4,    0.0         ;Speed down [cells/s]
  DefineVariable    r4Time,       REAL4,    0.0         ;Time step of this picture [s]
  DefineVariable    r8Clock,      REAL8,    0.0         ;Game time [s]
  DefineVariable    qCounter,     QWORD,    0
  DefineVariable    qFrequency,   QWORD,    1
  DefineVariable    bActive,      DWORD,    FALSE
  DefineVariable    bCaptured,    DWORD,    FALSE
  DefineVariable    bFullScreen,  DWORD,    FALSE
  DefineVariable    bAltUsed,     DWORD,    FALSE       ;Another key was pressed together with Alt
  DefineVariable    bShowMap,     DWORD,    TRUE
  DefineVariable    bShowAll,     DWORD,    FALSE       ;The map shows the whole level
  DefineVariable    bShowInfo,    DWORD,    FALSE
  DefineVariable    dRandom,      DWORD,    12345
  DefineVariable    r4Flicker,    REAL4,    1.0
  DefineVariable    r4Part,       REAL4,    1.0         ;Size of the calculated picture, 1 = window
  DefineVariable    dSlow,        DWORD,    0           ;Number of slow or fast pictures one after the other
  DefineVariable    dFast,        DWORD,    0
  DefineVariable    r4RenderMs,   REAL4,    0.0         ;Average time to draw a picture
  DefineVariable    r4StepMs,     REAL4,    16.0        ;Average time between pictures
  DefineVariable    bTrigger,     DWORD,    FALSE       ;Left mouse button
  DefineVariable    bSoundOn,     DWORD,    TRUE
  DefineVariable    sdLastStep,   SDWORD,   0
  DefineVariable    dLevel,       DWORD,    1           ;1..LEVEL_COUNT
  DefineVariable    sdWheel,      SDWORD,   0
  DefineVariable    dSumRobots,   DWORD,    0           ;Results of the finished levels
  DefineVariable    dSumKills,    DWORD,    0
  DefineVariable    dSumCrystals, DWORD,    0
  DefineVariable    dSumTaken,    DWORD,    0
  DefineVariable    dSumSecrets,  DWORD,    0
  DefineVariable    dSumFound,    DWORD,    0
  DefineVariable    dSumShots,    DWORD,    0
  DefineVariable    dSumHits,     DWORD,    0
  DefineVariable    r4SumTime,    REAL4,    0.0
  DefineVariable    dMenu,        DWORD,    MENU_NONE   ;MENU_xxx
  DefineVariable    dMenuRoot,    DWORD,    MENU_TITLE  ;Menu behind the open one
  DefineVariable    dMenuItem,    DWORD,    0           ;Selected row
  DefineVariable    dMenuTop,     DWORD,    0           ;Position of the first row
  DefineVariable    dLastMouse,   DWORD,    -1
  DefineVariable    r4MenuTime,   REAL4,    0.0         ;[s]
  DefineVariable    dNameTick,    DWORD,    0           ;Last time without the page for the name [ms]
  DefineVariable    pMenuNote,    POINTER,  NULL        ;Text below the menu
  DefineVariable    dNewScore,    DWORD,    0
  DefineVariable    dNewLevel,    DWORD,    0
  DefineVariable    dNewSeconds,  DWORD,    0
  DefineVariable    dNewRank,     DWORD,    -1
  DefineVariable    Scores,       MAZESCORES,       {}
  DefineVariable    cPlayerName,  CHR,      NAME_CHARS + 4 dup(0)
  DefineVariable    cSlots,       CHR,      SLOT_CHARS*4 dup(0)
  DefineVariable    dUnit,        DWORD,    16          ;Size of the texts: 16 at a picture height of 720
  DefineVariable    hTextFont,    HFONT,    0
  DefineVariable    hBigFont,     HFONT,    0
  DefineVariable    xSavedStyle,  XWORD,    0
  DefineVariable    Placement,    WINDOWPLACEMENT,  {}
  DefineVariable    dSavedDpi,    DWORD,    96          ;DPI that belongs to Placement
  DefineVariable    bRestore,     DWORD,    FALSE       ;The window gets the old place back
  DefineVariable    bKeys,        BYTE,     256 dup(FALSE)
  DefineVariable    bPad,         DWORD,    FALSE       ;A game controller is connected
  DefineVariable    bPadUsed,     DWORD,    FALSE       ;The controller was used after the last key or click
  DefineVariable    bPadText,     DWORD,    FALSE       ;The texts name the buttons of the controller
  DefineVariable    dPadStick,    DWORD,    0           ;PAD_xxx, direction of the left stick in the menu
  DefineVariable    r4PadHurt,    REAL4,    0.0         ;Values of the last picture, for the vibration
  DefineVariable    r4PadFlash,   REAL4,    0.0
  DefineVariable    dPadState,    DWORD,    GAME_PLAY
ObjectEnd

.const
;Description for SceneLight: rooms without a sky
MazeLook        SCENELOOK {NULL, {0.0, 1.0, 0.0}, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, \
                           0.0, 0.0, 0.0, 0.0, 0.0, 0.0, {0.0, 0.0, 0.0}, 0.0, 0.0, FALSE, \
                           0.15, 0.62, FALSE}           ;Reflection of polished floors: from above, at a flat angle
r4MaxStep         REAL4     0.05                        ;Longest time step of a picture [s]
r4SubStep         REAL4     0.01                        ;Time step of the movement [s]
r4WalkSpeed       REAL4     2.4                         ;[cells/s]
r4RunSpeed        REAL4     4.4
r4Response        REAL4     12.0                        ;Change of the speed [1/s]
PlayerBody        MAZEBODY  {0.22, 0.75, 100.0}         ;Radius, height, may fall down any distance
r4StairSpeed      REAL4     4.0                         ;Change of the height on stairs [cells/s]
r4Gravity         REAL4     9.0                         ;[cells/s^2]
r4TurnSpeed       REAL4     2.3                         ;Keyboard [rad/s]
r4PadTurn         REAL4     3.0                         ;Game controller [rad/s]
r4PadLook         REAL4     1.6
r4MouseSpeed      REAL4     0.0022                      ;[rad/count]
r4PitchMax        REAL4     0.8
r4PitchMin        REAL4     -0.8                        ;The same downwards
r4EyeHeight       REAL4     0.55

r4BobHeight       REAL4     0.012
r4BobRate         REAL4     5.5                         ;[rad/cell]
r4WedgeReserve    REAL4     1.03
r4MapEyeDots      REAL4     3.0
r4MapFullDots     REAL4     5.0                         ;The same on the map of the whole level
r4Average         REAL4     0.05
r8Thousand        REAL8     1000.0                      ;ms per second
r4Thousand        REAL4     1000.0                      ;ms per second
r4FlickerStep     REAL4     0.25
r4FlickerLow      REAL4     0.35
r4RandomScale     REAL4     3.0517578e-5                ;1/32768
r4Threats         REAL4     0.8, 1.0, 1.15, 1.0              ;Damage by robots in each level

;Color and text of the legend. The color 0 starts a new line, a text without a pointer is the end
MAPLEGEND struc
  dColor        DWORD     ?
  pText         POINTER   ?
MAPLEGEND ends

MapRobotColors    DWORD     MAP_COL_GUARD, MAP_COL_DOG, MAP_COL_HEAVY, MAP_COL_BOSS   ;Order of ROBOT_xxx

CStr szMapYou,     "You"
CStr szMapGuard,   "Robot"
CStr szMapDog,     "Dog"
CStr szMapHeavy,   "Heavy robot"
CStr szMapBoss,    "Last robot"
CStr szMapCrystal, "Crystal"
CStr szMapKey,     "Key"
CStr szMapMedkit,  "Health"
CStr szMapAmmo,    "Ammunition"
CStr szMapWeapon,  "Weapon"
CStr szMapDoor,    "Door"
CStr szMapLocked,  "Locked door"
CStr szMapSecret,  "Secret wall"
CStr szMapExit,    "Exit"

align @WordSize
MapLegend         MAPLEGEND {MAP_COL_PLAYER,  offset szMapYou}
                  MAPLEGEND {MAP_COL_GUARD,   offset szMapGuard}
                  MAPLEGEND {MAP_COL_DOG,     offset szMapDog}
                  MAPLEGEND {MAP_COL_HEAVY,   offset szMapHeavy}
                  MAPLEGEND {MAP_COL_BOSS,    offset szMapBoss}
                  MAPLEGEND {0,               offset szMapCrystal}
                  MAPLEGEND {MAP_COL_CRYSTAL, offset szMapCrystal}
                  MAPLEGEND {MAP_COL_KEY,     offset szMapKey}
                  MAPLEGEND {MAP_COL_MEDKIT,  offset szMapMedkit}
                  MAPLEGEND {MAP_COL_AMMO,    offset szMapAmmo}
                  MAPLEGEND {MAP_COL_WEAPON,  offset szMapWeapon}
                  MAPLEGEND {0,               offset szMapDoor}
                  MAPLEGEND {MAP_COL_DOOR,    offset szMapDoor}
                  MAPLEGEND {MAP_COL_LOCKED,  offset szMapLocked}
                  MAPLEGEND {MAP_COL_SECRET,  offset szMapSecret}
                  MAPLEGEND {MAP_COL_EXIT,    offset szMapExit}
                  MAPLEGEND {0,               NULL}

TextureNames      POINTER   offset szTexBrick, offset szTexStone, offset szTexWood, offset szTexMetal
                  POINTER   offset szTexTiles, offset szTexSlabs, offset szTexCeiling, offset szTexLamp
                  POINTER   offset szTexDoor, offset szTexLocked, offset szTexExit
CStr szTexBrick,   "TEX_BRICK"
CStr szTexStone,   "TEX_STONE"
CStr szTexWood,    "TEX_WOOD"
CStr szTexMetal,   "TEX_METAL"
CStr szTexTiles,   "TEX_TILES"
CStr szTexSlabs,   "TEX_SLABS"
CStr szTexCeiling, "TEX_CEILING"
CStr szTexLamp,    "TEX_LAMP"
CStr szTexDoor,    "TEX_DOOR"
CStr szTexLocked,  "TEX_LOCKED"
CStr szTexExit,    "TEX_EXIT"

.code

; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.CaptureMouse
; Purpose:    Use the mouse to look around or give it back.
; Arguments:  Arg1: TRUE = use the mouse.
; Return:     Nothing.

Method Application.CaptureMouse, uses xsi, bCapture:DWORD
  local Rct:RECT, Rid:RAWINPUTDEVICE

  SetObject xsi
  mov eax, bCapture
  .if eax != [xsi].bCaptured
    mov [xsi].bCaptured, eax
    .if eax == FALSE
      OCall xsi.ReleaseKeys
    .endif
    mov eax, bCapture
    mov Rid.usUsagePage, 1                              ;Generic desktop controls
    mov Rid.usUsage, 2                                  ;Mouse
    .if eax != FALSE
      mov Rid.dwFlags, 0
      m2m Rid.hwndTarget, [xsi].hWnd, xax
      invoke RegisterRawInputDevices, addr Rid, 1, sizeof Rid
      OCall xsi.GetWorkRect, addr Rct                   ;Not over the caption
      invoke ClientToScreen, [xsi].hWnd, addr Rct.left
      invoke ClientToScreen, [xsi].hWnd, addr Rct.right
      invoke ClipCursor, addr Rct
      invoke SetCursor, 0
    .else
      mov Rid.dwFlags, RIDEV_REMOVE
      m2z Rid.hwndTarget
      invoke RegisterRawInputDevices, addr Rid, 1, sizeof Rid
      invoke ClipCursor, NULL
      invoke LoadCursor, 0, IDC_ARROW
      invoke SetCursor, xax
    .endif
  .endif
MethodEnd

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
    comiss xmm0, r4MzOne
    .if CARRY?
      mulss xmm0, $CReal4(1.12)
      movss r4New, xmm0
      OCall xsi.SetPart, r4New
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  .if [xsi].hTextFont != 0
    invoke DeleteObject, [xsi].hTextFont
  .endif
  .if [xsi].hBigFont != 0
    invoke DeleteObject, [xsi].hBigFont
  .endif
  .if [xsi].Menu.hMenu != 0                             ;0 = no window
    mov [xsi].Menu.dClientBar, TRUE                     ;FALSE in full screen. Done destroys the menu only with TRUE
    OCall [xsi].Menu::NeoMenu.Done
  .endif
  OCall [xsi].Pad::XInputPad.Done
  OCall [xsi].Game::MazeGame.Done
  OCall [xsi].Sound::SoundMixer.Done
  OCall [xsi].Level::MazeLevel.Done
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
; Macros:     Scaled, AddScaled, SubScaled
; Purpose:    Scaled: eax = distance, adapted to the size of the picture (720 pixels: unchanged).
;             AddScaled, SubScaled: change a variable by such a distance.

Scaled macro Value:req
  imul eax, [xsi].dUnit, Value
  shr eax, 4                                            ;;/16
endm

AddScaled macro Target:req, Value:req
  Scaled Value
  add Target, eax
endm

SubScaled macro Target:req, Value:req
  Scaled Value
  sub Target, eax
endm

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawBossBar
; Purpose:    Show the health of the last robot as soon as it has seen the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawBossBar, uses xbx xdi xsi
  local dTop:DWORD, dHigh:DWORD, dWidth:DWORD, sdX:SDWORD, sdHealth:SDWORD

  SetObject xsi
  lea xbx, [xsi].Game.Robots
  mov edi, [xsi].Level.dRobotCount
  .while edi != 0
    .if [xbx].MAZEROBOT.dType == ROBOT_BOSS
      .break .if [xbx].MAZEROBOT.dState == ROBOT_DEAD || [xbx].MAZEROBOT.dState == ROBOT_PATROL
      m2m sdHealth, [xbx].MAZEROBOT.sdHealth, eax
      GameTypeOf xdi, xbx
      mov eax, [xsi].Camera.dSizeX
      shr eax, 2
      mov dWidth, eax
      mov ecx, [xsi].Camera.dSizeX
      sub ecx, eax
      shr ecx, 1
      mov sdX, ecx
      Scaled 14                                         ;Distance to the upper edge
      mov dTop, eax
      Scaled BOSS_BAR_HEIGHT
      mov dHigh, eax
      OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, dTop, dWidth, dHigh, 00301010h ;Dark background of the bar
      mov eax, dWidth
      imul sdHealth
      idiv [xdi].MAZETYPE.sdHealth
      .if eax != 0
        mov dWidth, eax
        OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, dTop, dWidth, dHigh, 00C050E0h ;Violet
      .endif
      .break
    .endif
    add xbx, sizeof MAZEROBOT
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawInfo
; Purpose:    Write the text of the picture with GDI.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawInfo, uses xbx xdi xsi
  local cText[256]:CHR, Rct:RECT, dFps:DWORD, dMs10:DWORD, dHintTime:DWORD, dColor:DWORD
  local dAmmo:DWORD, pName:POINTER, pHint:POINTER

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  invoke SelectObject, xbx, [xsi].hTextFont
  invoke SetBkMode, xbx, TRANSPARENT
  invoke SetTextColor, xbx, $RGB(235, 220, 180)
  Scaled MAP_LEFT
  mov Rct.left, eax
  Scaled 8
  mov Rct.top, eax
  mov eax, [xsi].Camera.dSizeX
  sub eax, Rct.left                                           ;Distance to the right edge
  mov Rct.right, eax
  mov eax, [xsi].Camera.dSizeY
  sub eax, Rct.top                                           ;Distance to the lower edge
  mov Rct.bottom, eax

  .if [xsi].dMenu != MENU_NONE
    OCall xsi.DrawMenu
    invoke GdiFlush
    ExitMethod
  .endif

  invoke wsprintf, addr cText, $OfsCStr("Score %u    Level %u    Robots: %u of %u    Crystals: %u of %u"), \
                   [xsi].Game.dScore, [xsi].dLevel, \
                   [xsi].Game.dKills, [xsi].Level.dRobotCount, [xsi].Level.dCrystalsTaken, [xsi].Level.dCrystals
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_TOP, $RGB(235, 220, 180)

  .if [xsi].bShowAll != FALSE
    OCall xsi.DrawLegend
  .endif

  .if [xsi].bShowInfo != FALSE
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
    mov dHintTime, edx
    lea xdi, [xsi].Camera
    .if [xsi].Small.pPixels != NULL
      lea xdi, [xsi].Small
    .endif
    invoke wsprintf, addr cText, $OfsCStr("%u fps, %u.%u ms, %u triangles, %u threads, %u x %u"), \
                     dFps, dMs10, dHintTime, [xdi].$Obj(D3RasterCamera).dTriCount, [xdi].$Obj(D3RasterCamera).dThreads, \
                     [xdi].$Obj(D3RasterCamera).dSizeX, [xdi].$Obj(D3RasterCamera).dSizeY
    invoke DrawText, xbx, addr cText, -1, addr Rct, DT_CENTER or DT_BOTTOM or DT_SINGLELINE or DT_NOPREFIX
  .endif

  .if [xsi].Game.dState == GAME_PLAY
    fld [xsi].r8Clock
    fistp dHintTime
    .if dHintTime < HINT_SECONDS && [xsi].bShowAll == FALSE   ;The large map needs the place
      AddScaled Rct.top, 26                                   ;Below the first line
      SelectHint pHint, "Click: use the mouse to look and shoot    W A S D: walk    Shift: run    Space or right button: open", \
                 "Left stick: walk    Right stick: look    RT: shoot    LT: run    A: open"
      invoke WriteShadowText, xbx, pHint, \
                             addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
      AddScaled Rct.top, 22                                   ;Next line
      SelectHint pHint, "1 2 3 or wheel: weapon    M: map    F5/F9: save/load    Esc: menu    F11: full screen", \
                 "LB, RB: weapon    Back: map    Start: menu, save and load"
      invoke WriteShadowText, xbx, pHint, \
                             addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
      AddScaled Rct.top, 22
      SelectHint pHint, "Without mouse: arrows and Ctrl", \
                 "Mouse and keyboard can still be used"
      invoke WriteShadowText, xbx, pHint, \
                             addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
      Scaled 8                                          ;Back to the first line
      mov Rct.top, eax
    .endif

    ;Health, ammunition and key
    invoke SelectObject, xbx, [xsi].hBigFont
    mov dColor, $RGB(150, 230, 150)
    .if [xsi].Game.sdHealth < 30                        ;Red below 30, yellow below 60
      mov dColor, $RGB(255, 80, 60)
    .elseif [xsi].Game.sdHealth < 60
      mov dColor, $RGB(250, 210, 90)
    .endif
    invoke wsprintf, addr cText, $OfsCStr("Health %d"), [xsi].Game.sdHealth
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_LEFT or DT_BOTTOM, dColor
    mov dColor, $RGB(235, 220, 180)
    OCall [xsi].Game::MazeGame.CurrentAmmo
    mov dAmmo, eax
    .if eax < 4
      mov dColor, $RGB(255, 80, 60)
    .endif
    lea xcx, GameWeaponNames
    mov eax, [xsi].Game.dWeapon
    mov xax, [xcx + sizeof(POINTER)*xax]
    mov pName, xax
    invoke wsprintf, addr cText, $OfsCStr("%s  %u"), pName, dAmmo
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_RIGHT or DT_BOTTOM, dColor
    .if [xsi].Game.bKey != FALSE
      SubScaled Rct.bottom, 40                                ;Above the health
      invoke WriteShadowText, xbx, $OfsCStr("Key"), addr Rct, DT_LEFT or DT_BOTTOM, $RGB(255, 206, 60)
      AddScaled Rct.bottom, 40
    .endif
    .if [xsi].Game.r4Message != 0
      mov eax, [xsi].Camera.dSizeY
      shr eax, 2
      sub Rct.bottom, eax
      invoke WriteShadowText, xbx, [xsi].Game.pMessage, addr Rct, DT_CENTER or DT_BOTTOM, $RGB(255, 235, 170)
    .endif
  .else
    OCall xsi.DrawResult
  .endif
  invoke GdiFlush                                       ;The next picture is drawn without GDI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawKey
; Purpose:    Draw the symbol of a key on the map of the whole level.
; Arguments:  Arg1: Center X [pixels].
;             Arg2: Center Y [pixels].
; Return:     Nothing.
; Note:       The symbol has 6 x 3 units: a ring of 3 x 3, the shaft and a tooth.

Method Application.DrawKey, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local dWide:DWORD, dHigh:DWORD, sdPosX:SDWORD, sdPosY:SDWORD

  SetObject xsi
  OCall xsi.MapCell
  xor edx, edx
  mov ecx, 3
  div ecx                                               ;Unit: a third of a cell
  mov ebx, eax
  lea edi, [xbx + 2*xbx]                                ;3 units
  sub sdX, edi                                          ;Left edge
  mov eax, edi
  shr eax, 1
  sub sdY, eax                                          ;Upper edge

  ;Dark border, 1 pixel on each side
  mov eax, sdX
  dec eax
  mov sdPosX, eax
  mov eax, sdY
  dec eax
  mov sdPosY, eax
  lea eax, [xdi + 2]
  mov dHigh, eax
  lea eax, [2*xdi + 2]
  mov dWide, eax
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdPosX, sdPosY, dWide, dHigh, MAP_COL_BACK

  OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, edi, edi, MAP_COL_KEY           ;Ring
  mov eax, sdX
  add eax, ebx
  mov sdPosX, eax
  mov eax, sdY
  add eax, ebx
  mov sdPosY, eax
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdPosX, sdPosY, ebx, ebx, MAP_COL_BACK    ;Hole
  mov eax, sdX
  add eax, edi
  mov sdPosX, eax
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdPosX, sdPosY, edi, ebx, MAP_COL_KEY     ;Shaft
  add sdPosX, ebx
  add sdPosX, ebx
  add sdPosY, ebx
  OCall [xsi].Camera::D3RasterCamera.FillBox, sdPosX, sdPosY, ebx, ebx, MAP_COL_KEY     ;Tooth
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawLegend
; Purpose:    Explain the colors below the map of the whole level.
; Arguments:  None.
; Return:     Nothing.
; Note:       The font of the texts is selected.

Method Application.DrawLegend, uses xbx xdi xsi
  local Rct:RECT, TextSize:POINTL, dColor:DWORD, pText:POINTER, dChars:DWORD

  SetObject xsi
  OCall xsi.MapCell
  imul eax, [xsi].Level.dRows
  mov Rct.top, eax
  AddScaled Rct.top, MAP_LEFT + 4                       ;4 = distance to the map
  Scaled MAP_LEFT + 4
  mov Rct.left, eax
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  m2m Rct.bottom, [xsi].Camera.dSizeY, eax
  mov xdi, [xsi].Camera.hDC
  lea xbx, MapLegend
  .while [xbx].MAPLEGEND.pText != NULL
    mov eax, [xbx].MAPLEGEND.dColor
    .if eax == 0
      AddScaled Rct.top, MAP_FULL_ROW
      Scaled MAP_LEFT + 4
      mov Rct.left, eax
    .else
      bswap eax                                         ;00RRGGBBh -> COLORREF
      shr eax, 8
      mov dColor, eax
      mov xax, [xbx].MAPLEGEND.pText
      mov pText, xax
      invoke WriteShadowText, xdi, pText, addr Rct, DT_LEFT or DT_TOP, dColor
      invoke lstrlen, pText
      mov dChars, eax
      invoke GetTextExtentPoint32, xdi, pText, dChars, addr TextSize
      mov eax, TextSize.x
      add Rct.left, eax
      AddScaled Rct.left, 14                            ;Distance between the words
    .endif
    add xbx, sizeof MAPLEGEND
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawMap
; Purpose:    Draw the explored part of the level, or all of it with the robots and secret walls.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawMap, uses xbx xdi xsi
  local dRow:DWORD, dCol:DWORD, sdX:SDWORD, sdY:SDWORD, dColor:DWORD, dTop:DWORD, dDot:DWORD
  local r4Angle:REAL4, dCell:DWORD, dLeft:DWORD, dBox:DWORD, sdBase:SDWORD, dInset:DWORD, r4Dots:REAL4

  SetObject xsi
  OCall xsi.MapCell
  mov dCell, eax
  Scaled MAP_LEFT
  mov dLeft, eax
  mov dTop, eax
  .if [xsi].bShowAll != FALSE                           ;Dark background, 1 pixel larger on each side
    mov eax, [xsi].Level.dCols
    imul eax, dCell
    mov sdX, eax
    Scaled MAP_LEGEND_WIDTH
    .if SDWORD ptr eax > sdX
      mov sdX, eax
    .endif
    inc sdX
    mov eax, [xsi].Level.dRows
    imul eax, dCell
    inc eax
    mov sdY, eax
    AddScaled sdY, MAP_LEGEND_HEIGHT
    mov eax, dLeft
    dec eax
    mov sdBase, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdBase, sdBase, sdX, sdY, MAP_COL_BACK
  .endif
  mov eax, dCell
  dec eax
  mov dBox, eax                                         ;1 pixel between the cells
  mov dRow, 0
  .while TRUE
    mov eax, dRow
    .break .if eax >= [xsi].Level.dRows
    mov ecx, [xsi].Level.dRows                          ;North is up
    dec ecx
    sub ecx, eax
    imul ecx, dCell
    add ecx, dTop
    mov sdY, ecx
    mov dCol, 0
    .while TRUE
      mov eax, dCol
      .break .if eax >= [xsi].Level.dCols
      mov ecx, dRow
      shl ecx, 6                                        ;64 = MAZE_MAX_SIZE
      add ecx, eax
      shl ecx, 4                                        ;sizeof MAZECELL
      add xcx, [xsi].Level.pCells
      mov edx, [xcx].MAZECELL.dSeen
      or edx, [xsi].bShowAll
      .if [xcx].MAZECELL.bSolid == 0 && edx != 0
        test [xcx].MAZECELL.bShut, SHUT_SECRET          ;It looks like a wall
        .if !ZERO?
          cmp [xsi].bShowAll, FALSE
          je @@NextCell
          mov dColor, MAP_COL_SECRET
        .else
          movzx edx, [xcx].MAZECELL.bFloor
          imul edx, edx, MAP_COL_STEP
          .if [xcx].MAZECELL.dSeen != 0
            add edx, MAP_COL_FLOOR
          .else
            add edx, MAP_COL_UNSEEN
          .endif
          mov dColor, edx
          .if [xcx].MAZECELL.bLampType != 0
            .if [xsi].bShowAll == FALSE                 ;The whole level has more important things
              mov dColor, MAP_COL_LAMP
            .endif
          .elseif [xcx].MAZECELL.bShut != 0
            mov dColor, MAP_COL_DOOR
          .elseif [xcx].MAZECELL.bFloorTex == TEX_EXIT
            mov dColor, MAP_COL_EXIT
          .endif
        .endif
        imul eax, dCell
        add eax, dLeft
        mov sdX, eax
        OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dBox, dBox, dColor
      .endif
@@NextCell:
      inc dCol
    .endw
    inc dRow
  .endw

  .if [xsi].bShowAll != FALSE                           ;Doors that need the key
    lea xbx, [xsi].Level.Doors
    mov edi, [xsi].Level.dDoorCount
    .while edi != 0
      .if [xbx].MAZEDOOR.dLocked == LOCK_KEY
        mov eax, [xbx].MAZEDOOR.sdX
        imul eax, dCell
        add eax, dLeft
        mov sdX, eax
        mov eax, [xsi].Level.dRows
        dec eax
        sub eax, [xbx].MAZEDOOR.sdZ
        imul eax, dCell
        add eax, dTop
        mov sdY, eax
        OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dBox, dBox, MAP_COL_LOCKED
      .endif
      add xbx, sizeof MAZEDOOR
      dec edi
    .endw
  .endif

  ;Items that were seen, 1 pixel smaller on each side, on the large map a sixth of the cell
  mov dInset, 1
  .if [xsi].bShowAll != FALSE
    mov eax, dCell
    xor edx, edx
    mov ecx, 6
    div ecx
    mov dInset, eax
  .endif
  mov eax, dInset
  add eax, eax
  sub dBox, eax
  lea xbx, [xsi].Level.Items
  mov edi, [xsi].Level.dItemCount
  .while edi != 0
    mov ecx, [xbx].MAZEITEM.dCell
    shl ecx, 4
    add xcx, [xsi].Level.pCells
    mov edx, [xcx].MAZECELL.dSeen
    or edx, [xsi].bShowAll
    .if [xbx].MAZEITEM.dTaken == FALSE && edx != 0
      cvttss2si eax, [xbx].MAZEITEM.r4X
      imul eax, dCell
      add eax, dLeft
      add eax, dInset
      mov sdX, eax
      cvttss2si eax, [xbx].MAZEITEM.r4Z
      mov ecx, [xsi].Level.dRows
      dec ecx
      sub ecx, eax
      imul ecx, dCell
      add ecx, dTop
      add ecx, dInset
      mov sdY, ecx
      mov dColor, MAP_COL_CRYSTAL
      .if [xbx].MAZEITEM.dKind == ITEM_MEDKIT
        mov dColor, MAP_COL_MEDKIT
      .elseif [xbx].MAZEITEM.dKind == ITEM_AMMO || [xbx].MAZEITEM.dKind == ITEM_SHELLS
        mov dColor, MAP_COL_AMMO
      .elseif [xbx].MAZEITEM.dKind == ITEM_KEY
        mov dColor, MAP_COL_KEY
      .elseif [xbx].MAZEITEM.dKind >= ITEM_SHOTGUN
        mov dColor, MAP_COL_WEAPON
      .endif
      OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dBox, dBox, dColor
    .endif
    add xbx, sizeof MAZEITEM
    dec edi
  .endw

  .if [xsi].bShowAll != FALSE
    lea xbx, [xsi].Game.Robots                          ;Robots that still stand
    mov edi, [xsi].Level.dRobotCount
    .while edi != 0
      .if [xbx].MAZEROBOT.dState != ROBOT_DEAD
        mov eax, dCell
        dec eax
        mov dBox, eax                                   ;As large as a cell of the floor
        .if [xbx].MAZEROBOT.dType == ROBOT_BOSS
          mov ecx, eax
          shr ecx, 1
          add dBox, ecx                                 ;Half as large again
        .endif
        mov ecx, dBox
        shr ecx, 1
        neg ecx
        add ecx, dLeft
        mov sdBase, ecx                                 ;Left and top edge of the map - half the size
        fld [xbx].MAZEROBOT.r4X
        fimul dCell
        fistp sdX
        fild [xsi].Level.dRows
        fsub [xbx].MAZEROBOT.r4Z
        fimul dCell
        fistp sdY
        mov eax, sdBase
        add sdX, eax
        add sdY, eax
        mov ecx, [xbx].MAZEROBOT.dType
        lea xdx, MapRobotColors
        m2m dColor, DWORD ptr [xdx + 4*xcx], eax
        OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dBox, dBox, dColor
        GameTypeOf xcx, xbx
        .if [xcx].MAZETYPE.dDrop == ITEM_KEY            ;It has the key: symbol above it
          mov eax, dBox
          shr eax, 1
          add sdX, eax
          mov eax, dCell
          shr eax, 1
          sub sdY, eax                                  ;The center is half a cell above the robot
          OCall xsi.DrawKey, sdX, sdY
        .endif
      .endif
      add xbx, sizeof MAZEROBOT
      dec edi
    .endw

    lea xbx, [xsi].Level.Items                          ;Keys, over everything else
    mov edi, [xsi].Level.dItemCount
    .while edi != 0
      .if [xbx].MAZEITEM.dTaken == FALSE && [xbx].MAZEITEM.dKind == ITEM_KEY
        fld [xbx].MAZEITEM.r4X
        fimul dCell
        fistp sdX
        fild [xsi].Level.dRows
        fsub [xbx].MAZEITEM.r4Z
        fimul dCell
        fistp sdY
        mov eax, dLeft
        add sdX, eax
        add sdY, eax
        OCall xsi.DrawKey, sdX, sdY
      .endif
      add xbx, sizeof MAZEITEM
      dec edi
    .endw
  .endif

  ;Player: 4 points in the direction of view
  m2m r4Dots, r4MapEyeDots, eax
  Scaled 2
  .if [xsi].bShowAll != FALSE
    m2m r4Dots, r4MapFullDots, eax
    Scaled 4
  .endif
  mov dBox, eax                                         ;Size of a point
  mov ecx, dLeft
  shr eax, 1
  sub ecx, eax
  mov sdBase, ecx
  mov dDot, 0
  .while dDot < 4
    fld [xsi].r4Yaw
    fsincos                                             ;cos, sin
    fild dDot
    fmul r4Dots
    fmul st(2), st(0)
    fmulp st(1), st(0)                                  ;Distance*cos, Distance*sin
    fild [xsi].Level.dRows
    fsub [xsi].r4PosZ
    fimul dCell
    fsubrp st(1), st(0)                                 ;Y
    fistp sdY
    fld [xsi].r4PosX
    fimul dCell
    faddp st(1), st(0)
    fistp sdX
    mov eax, sdBase
    add sdX, eax
    add sdY, eax
    mov edi, dBox
    mov dColor, 00FFE070h                               ;Direction: yellow
    .if dDot == 0
      mov eax, edi
      shr eax, 1
      sub sdX, eax
      sub sdY, eax
      add edi, edi                                      ;Twice as large
      mov dColor, 00FF7040h                             ;Player: orange
    .endif
    .if [xsi].bShowAll != FALSE
      mov dColor, MAP_COL_PLAYER
    .endif
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, edi, edi, dColor
    inc dDot
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawPicture
; Purpose:    Draw the view of the player.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawPicture, uses xbx xdi xsi
  local Rotation:D3Vector, Position:D3Vector, Wedge:MAZEWEDGE
  local r4Depth:REAL4, r4Side:REAL4, r4Sin:REAL4, r4Cos:REAL4, qBegin:QWORD, qEnd:QWORD
  local dThin:DWORD, dLong:DWORD, sdNear:SDWORD, r4Boost:REAL4, sdX:SDWORD, sdY:SDWORD, dTint:DWORD, bWeapon:DWORD
  local pCam:$ObjPtr(D3RasterCamera)

  SetObject xsi
  invoke QueryPerformanceCounter, addr qBegin
  m2m Rotation.r4X, [xsi].r4Pitch, eax
  m2m Rotation.r4Y, [xsi].r4Yaw, eax
  m2z Rotation.r4Z
  m2m Position.r4X, [xsi].r4PosX, eax
  m2m Position.r4Y, [xsi].r4PosY, eax
  m2m Position.r4Z, [xsi].r4PosZ, eax
  ;An eye exactly between two cells would only see one of them
  for Item, <Position.r4X, Position.r4Z>
    cvttss2si eax, Item
    cvtsi2ss xmm0, eax
    comiss xmm0, Item
    .if ZERO?
      addss xmm0, $CReal4(0.0005)
      movss Item, xmm0
    .endif
  endm
  OCall [xsi].Camera::D3RasterCamera.Move, addr Rotation, addr Position
  lea xdi, [xsi].Camera
  .if [xsi].Small.pPixels != NULL                       ;The same view, smaller
    lea xdi, [xsi].Small
    SlCopy [xdi].$Obj(D3RasterCamera).VectronX.Vt, [xsi].Camera.VectronX.Vt
    SlCopy [xdi].$Obj(D3RasterCamera).VectronY.Vt, [xsi].Camera.VectronY.Vt
    SlCopy [xdi].$Obj(D3RasterCamera).VectronZ.Vt, [xsi].Camera.VectronZ.Vt
    SlCopy [xdi].$Obj(D3RasterCamera).Displacement, [xsi].Camera.Displacement
    m2m [xdi].$Obj(D3RasterCamera).r4ViewTan, [xsi].Camera.r4ViewTan, eax
  .endif
  mov pCam, xdi
  m2m [xsi].Level.r4Flicker, [xsi].r4Flicker, eax
  SlCopy [xsi].Level.Eye, Position
  ;The fire of the pistol lights the surroundings
  m2m r4Boost, r4MzOne, eax
  .if [xsi].Game.r4Flash != 0
    m2m r4Boost, $CReal4(2.2), eax
  .endif
  m2m [xsi].Level.r4Head, r4Boost, eax
  OCall xdi::D3RasterCamera.BeginScene
  OCall [xsi].Light::SceneLight.Prepare, pCam

  ;Horizontal range of view. It is wider if the player looks up or down:
  ;Depth = cos(Pitch) - Tan(vertical)*|sin(Pitch)|, Side = Tan(horizontal)
  fld [xsi].r4Pitch
  fsincos
  fxch st(1)
  fabs
  fmul [xsi].Camera.r4ViewTan
  fsubp st(1), st(0)
  fstp r4Depth
  fild [xsi].Camera.dSizeX
  fidiv [xsi].Camera.dSizeY
  fmul [xsi].Camera.r4ViewTan
  fmul r4WedgeReserve
  fstp r4Side
  fld [xsi].r4Yaw
  fsincos
  fstp r4Cos
  fstp r4Sin
  ;Left = Forward*Depth - Right*Side, Forward = (sin, cos), Right = (cos, -sin)
  fld r4Sin
  fmul r4Depth
  fld r4Cos
  fmul r4Side
  fld st(1)
  fsub st(0), st(1)
  fstp Wedge.r4Lx
  faddp st(1), st(0)
  fstp Wedge.r4Rx
  fld r4Cos
  fmul r4Depth
  fld r4Sin
  fmul r4Side
  fld st(1)
  fadd st(0), st(1)
  fstp Wedge.r4Lz
  fsubp st(1), st(0)
  fstp Wedge.r4Rz
  OCall [xsi].Game::MazeGame.PrepareLight
  OCall [xsi].Level::MazeLevel.DrawView, pCam, addr Position, addr Wedge

  xor eax, eax
  .if [xsi].Game.dState == GAME_PLAY && [xsi].dMenu == MENU_NONE
    inc eax
  .endif
  mov bWeapon, eax
  m2m [xsi].Game.pCamera, pCam, xax
  OCall [xsi].Game::MazeGame.Draw, bWeapon
  OCall pCam::D3RasterCamera.EndScene
  OCall [xsi].Light::SceneLight.Draw, pCam, [xsi].r4MenuTime
  invoke CrystalDraw, pCam, addr [xsi].Light
  OCall [xsi].Game::MazeGame.DrawGlows
  .if [xsi].Small.pPixels != NULL
    OCall [xsi].Light::SceneLight.Enlarge, addr [xsi].Small, addr [xsi].Camera
  .endif

  .if [xsi].dMenu != MENU_NONE
    OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, 00000410h ;Dark blue
  .elseif [xsi].Game.dState == GAME_PLAY
    ;Red after a hit, bright after an item
    fld [xsi].Game.r4Hurt
    fmul $CReal4(110.0)                                 ;Red, 0..255
    fistp dTint
    shl dTint, 16
    fld [xsi].Game.r4Glow
    fmul $CReal4(28.0)                                  ;Red and green: yellow, 0..255
    fistp sdX
    mov eax, sdX
    imul eax, eax, 00010100h                            ;The same for red and green
    add dTint, eax
    .if dTint != 0
      OCall [xsi].Camera::D3RasterCamera.Tint, FALSE, dTint
    .endif
    ;Crosshair
    mov eax, [xsi].Camera.dSizeX
    shr eax, 1
    mov sdX, eax
    mov eax, [xsi].Camera.dSizeY
    shr eax, 1
    mov sdY, eax
    Scaled 2                                            ;Crosshair: four lines around the middle
    mov dThin, eax
    Scaled 8
    mov dLong, eax
    Scaled 4
    mov sdNear, eax                                     ;Distance of the lines to the middle
    add eax, dLong
    sub sdX, eax
    mov eax, dThin
    shr eax, 1
    sub sdY, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dLong, dThin, 00E0F0D0h
    mov eax, sdNear
    add eax, sdNear
    add eax, dLong
    add sdX, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dLong, dThin, 00E0F0D0h
    mov eax, dThin
    shr eax, 1
    add sdY, eax                                        ;The middle again
    add eax, sdNear
    sub sdX, eax
    mov eax, sdNear
    add eax, dLong
    sub sdY, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dThin, dLong, 00E0F0D0h
    mov eax, sdNear
    add eax, sdNear
    add eax, dLong
    add sdY, eax
    OCall [xsi].Camera::D3RasterCamera.FillBox, sdX, sdY, dThin, dLong, 00E0F0D0h
    OCall xsi.DrawBossBar
  .else
    mov dTint, 00081808h                                ;End of the level: green
    .if [xsi].Game.dState == GAME_LOST
      mov dTint, 00380000h                              ;Killed: red
    .endif
    OCall [xsi].Camera::D3RasterCamera.Tint, TRUE, dTint
  .endif

  mov eax, [xsi].bShowMap
  or eax, [xsi].bShowAll
  .if eax != FALSE && [xsi].dMenu == MENU_NONE
    OCall xsi.DrawMap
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
  OCall xsi.AdaptSize
  OCall xsi.DrawInfo
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.DrawResult
; Purpose:    Write the result of the game. DrawInfo has prepared the device context.
; Arguments:  None.
; Return:     Nothing.

Method Application.DrawResult, uses xbx xsi
  local pHint:POINTER
  local cText[128]:CHR, Rct:RECT, dSeconds:DWORD, dMinutes:DWORD, dPercent:DWORD
  local dKills:DWORD, dRobots:DWORD, dTaken:DWORD, dCrystals:DWORD, dFound:DWORD, dSecrets:DWORD
  local dShots:DWORD, dHits:DWORD, bAll:DWORD

  SetObject xsi
  mov xbx, [xsi].Camera.hDC
  mov Rct.left, 0
  m2m Rct.right, [xsi].Camera.dSizeX, eax
  mov eax, [xsi].Camera.dSizeY
  mov Rct.bottom, eax
  shr eax, 1
  mov Rct.top, eax
  SubScaled Rct.top, 130                                ;Upper edge of the text
  mov bAll, FALSE
  invoke SelectObject, xbx, [xsi].hBigFont
  .if [xsi].Game.dState == GAME_LOST
    invoke WriteShadowText, xbx, $OfsCStr("The robots have stopped you"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 120, 90)
  .elseif [xsi].dLevel < LEVEL_COUNT
    invoke wsprintf, addr cText, $OfsCStr("Level %u finished"), [xsi].dLevel
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(120, 255, 160)
  .else
    invoke WriteShadowText, xbx, $OfsCStr("You have escaped from the maze"), addr Rct, DT_CENTER or DT_TOP, $RGB(120, 255, 160)
    ;Levels that were played one after the other
    .if [xsi].dSumRobots != 0
      mov bAll, TRUE
    .endif
  .endif
  AddScaled Rct.top, 56
  invoke SelectObject, xbx, [xsi].hTextFont

  ;Result of the level, after the last one: sum of all levels
  m2m dKills, [xsi].Game.dKills, eax
  m2m dRobots, [xsi].Level.dRobotCount, eax
  m2m dTaken, [xsi].Level.dCrystalsTaken, eax
  m2m dCrystals, [xsi].Level.dCrystals, eax
  m2m dFound, [xsi].Level.dSecretsFound, eax
  m2m dSecrets, [xsi].Level.dSecrets, eax
  m2m dShots, [xsi].Game.dShots, eax
  m2m dHits, [xsi].Game.dHits, eax
  fld [xsi].Game.r4Clock
  .if bAll != FALSE
    fadd [xsi].r4SumTime
    for Item, <Kills, Robots, Taken, Crystals, Found, Secrets, Shots, Hits>
      mov eax, [xsi].dSum&Item
      add d&Item, eax
    endm
  .endif
  fistp dSeconds
  .if bAll != FALSE
    invoke WriteShadowText, xbx, $OfsCStr("All levels"), addr Rct, DT_CENTER or DT_TOP, $RGB(255, 235, 170)
    AddScaled Rct.top, 30
  .endif

  mov eax, dSeconds
  xor edx, edx
  mov ecx, 60                                           ;Seconds per minute
  div ecx
  mov dMinutes, eax
  mov dSeconds, edx
  invoke wsprintf, addr cText, $OfsCStr("Time: %u:%02u"), dMinutes, dSeconds
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
  AddScaled Rct.top, 26
  invoke wsprintf, addr cText, $OfsCStr("Robots: %u of %u"), dKills, dRobots
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
  AddScaled Rct.top, 26
  invoke wsprintf, addr cText, $OfsCStr("Crystals: %u of %u"), dTaken, dCrystals
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
  AddScaled Rct.top, 26
  invoke wsprintf, addr cText, $OfsCStr("Secrets: %u of %u"), dFound, dSecrets
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
  AddScaled Rct.top, 26
  mov dPercent, 0
  .if dShots != 0
    mov eax, dHits
    imul eax, eax, 100                                  ;Percent
    xor edx, edx
    div dShots
    mov dPercent, eax
  .endif
  invoke wsprintf, addr cText, $OfsCStr("Shots: %u, %u%% hits"), dShots, dPercent
  invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(235, 220, 180)
  .if [xsi].Game.dState == GAME_WON
    AddScaled Rct.top, 26
    invoke wsprintf, addr cText, $OfsCStr("Score: %u, with %u for the time"), [xsi].Game.dScore, [xsi].Game.dTimeBonus
    invoke WriteShadowText, xbx, addr cText, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 206, 60)
  .endif
  AddScaled Rct.top, 50
  .if [xsi].Game.dState == GAME_LOST
    SelectHint pHint, "Press Enter or click to try the level again", "Press button A to try the level again"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 235, 170)
  .elseif [xsi].dLevel < LEVEL_COUNT
    SelectHint pHint, "Press Enter or click for the next level", "Press button A for the next level"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 235, 170)
  .else
    SelectHint pHint, "Press Enter or click to go on", "Press button A to go on"
    invoke WriteShadowText, xbx, pHint, addr Rct, DT_CENTER or DT_TOP, $RGB(255, 235, 170)
  .endif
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
  OCall [xsi].Light::SceneLight.SetLook, offset MazeLook
  for Item, <Camera, Small>                             ;See Common\SceneLight.inc
    m2z [xsi].Item.r4HeadB                              ;;MazeDrawFace calculates this light
    m2z [xsi].Item.r4HeadG
    m2z [xsi].Item.r4HeadR
    m2m [xsi].Item.r4Layer2, $CReal4(1.0e-6), eax       ;;The faces store materials there
  endm
  OCall [xsi].Models::SceneModels.Init, xsi
  invoke LightTexture, $OfsCStr("TEX_SHINE")
  mov [xsi].Models.pTexture, xax
  invoke GlowMake
  OCall [xsi].Level::MazeLevel.Init, xsi
  OCall [xsi].Pad::XInputPad.Init, xsi, -1              ;The first controller. Works without one too

  ;Textures
  xor ebx, ebx
  .while ebx < TEX_COUNT
    lea xax, TextureNames
    mov xdi, [xax + sizeof(POINTER)*xbx]
    invoke LightTexture, xdi
    mov [xsi + sizeof(POINTER)*xbx].$Obj(Application).Level.pTextures, xax
    .if [xsi + sizeof(POINTER)*xbx].$Obj(Application).Level.pTextures == NULL || [xsi].Light.dReady == FALSE || [xsi].Models.pCorners == NULL
      invoke MessageBox, 0, $OfsCStr("A texture can not be loaded."), offset szAppTitle, MB_OK or MB_ICONERROR
      ExitMethod                                        ;No window: Run returns immediately
    .endif
    inc ebx
  .endw

  OCall xsi.LoadLevel
  .if eax == FALSE
    invoke MessageBox, 0, $OfsCStr("The level can not be loaded. It needs a start (^ > v <) and at most 64 x 64 cells."), \
                       offset szAppTitle, MB_OK or MB_ICONERROR
    ExitMethod
  .endif
  OCall [xsi].Sound::SoundMixer.Init, xsi, offset SoundTable, SND_COUNT  ;Silent without an audio device
  OCall [xsi].Game::MazeGame.Init, xsi, addr [xsi].Scene, addr [xsi].Camera, addr [xsi].Models, addr [xsi].Level, \
                                   addr [xsi].Sound, addr [xsi].r4PosX
  invoke QueryPerformanceFrequency, addr [xsi].qFrequency
  invoke QueryPerformanceCounter, addr [xsi].qCounter
  m2m [xsi].Game.r4Threat, r4Threats[0], eax
  OCall xsi.Restart
  OCall xsi.ReadScores
  mov [xsi].dMenu, MENU_TITLE

  ;Window. Caption and menus have the colors of Windows
  invoke NeoCaptionFollow
  invoke CreateWindowEx, APPEXSTYLE, \
                         offset szMazeApp, offset szAppTitle, APPSTYLE, \
                         CW_USEDEFAULT, CW_USEDEFAULT, CLIENT_WIDTH, CLIENT_HEIGHT, NULL, NULL, hInstance, pSelf
  OCall xsi.SetMenuCaption, TRUE
  OCall [xsi].Menu::NeoMenu.Init, xsi, [xsi].hWnd, 0, 0, NULL, NULL, 0
  invoke CheckMenuItem, [xsi].Menu.hMenu, IDM_MAP, MF_BYCOMMAND or MF_CHECKED
  invoke CheckMenuItem, [xsi].Menu.hMenu, IDM_SOUND, MF_BYCOMMAND or MF_CHECKED
  invoke DpiFitWindow, [xsi].hWnd, CLIENT_WIDTH, CLIENT_HEIGHT + NEO_CAPTION ;Now the DPI is known
  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LoadLevel
; Purpose:    Load the level dLevel: LevelN.txt in the folder of the EXE or, if missing, the resource.
; Arguments:  None.
; Return:     eax = TRUE if succeeded.

Method Application.LoadLevel, uses xbx xsi
  local cPath[MAX_PATH + 16]:CHR, cName[16]:CHR, hFile:HANDLE, dSize:DWORD, dRead:DWORD, dResult:DWORD, hRes:HANDLE

  SetObject xsi
  mov dResult, FALSE
  invoke GetModuleFileName, 0, addr cPath, MAX_PATH
  invoke PathRemoveFileSpec, addr cPath
  invoke wsprintf, addr cName, $OfsCStr("\Level%u.txt"), [xsi].dLevel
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
        OCall [xsi].Level::MazeLevel.LoadText, xbx, dRead
        mov dResult, eax
        MemFree xbx
      .endif
    .endif
    invoke CloseHandle, hFile
  .endif
  .if dResult == FALSE
    invoke wsprintf, addr cName, $OfsCStr("LEVEL_%u"), [xsi].dLevel
    invoke FindResource, 0, addr cName, RT_RCDATA
    .if xax != 0
      mov hRes, xax
      mov dSize, $32($invoke(SizeofResource, 0, hRes))
      invoke LoadResource, 0, hRes
      invoke LockResource, xax
      mov xbx, xax
      OCall [xsi].Level::MazeLevel.LoadText, xbx, dSize
      mov dResult, eax
    .endif
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MapCell
; Purpose:    Get the size of a cell of the map.
; Arguments:  None.
; Return:     eax = Size [pixels], with the line between the cells.

Method Application.MapCell, uses xsi
  SetObject xsi
  Scaled MAP_CELL
  .if [xsi].bShowAll != FALSE
    mov ecx, [xsi].Level.dRows
    .if ecx < [xsi].Level.dCols
      mov ecx, [xsi].Level.dCols
    .endif
    inc ecx                                             ;Never 0
    Scaled MAP_FULL_SIZE
    xor edx, edx
    div ecx
    mov ecx, eax
    Scaled MAP_FULL_CELL
    .if eax > ecx
      mov eax, ecx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MovePlayer
; Purpose:    Move the player during the time step of the picture.
; Arguments:  None.
; Return:     Nothing.

KeyDown macro Key1:req, Key2:req
  xor eax, eax
  .if [xsi].bKeys[Key1] != FALSE || [xsi].bKeys[Key2] != FALSE
    inc eax
  .endif
endm

Method Application.MovePlayer, uses xbx xdi xsi
  local r4Ahead:REAL4, r4Right:REAL4, r4Sin:REAL4, r4Cos:REAL4, r4Speed:REAL4
  local r4WishX:REAL4, r4WishZ:REAL4, r4Left:REAL4, r4Step:REAL4, r4Blend:REAL4, r4Way:REAL4, sdTurn:SDWORD

  SetObject xsi
  ;Turn with the keyboard
  KeyDown VK_RIGHT, "E"
  mov ebx, eax
  KeyDown VK_LEFT, "Q"
  sub ebx, eax
  mov sdTurn, ebx
  fild sdTurn
  fmul r4TurnSpeed
  fmul [xsi].r4Time
  fadd [xsi].r4Yaw
  fldpi
  fadd st(0), st(0)
  fxch st(1)
  fprem                                                 ;-2*Pi < Yaw < 2*Pi
  fstp [xsi].r4Yaw
  fstp st(0)
  KeyDown VK_PRIOR, VK_PRIOR
  mov ebx, eax
  KeyDown VK_NEXT, VK_NEXT
  sub ebx, eax
  mov sdTurn, ebx
  fild sdTurn
  fmul [xsi].r4Time
  fadd [xsi].r4Pitch
  fstp [xsi].r4Pitch
  .if [xsi].bPad != FALSE                               ;Right stick
    fld [xsi].Pad.State.r4RX
    fmul r4PadTurn
    fmul [xsi].r4Time
    fadd [xsi].r4Yaw
    fstp [xsi].r4Yaw
    fld [xsi].Pad.State.r4RY
    fmul r4PadLook
    fmul [xsi].r4Time
    fadd [xsi].r4Pitch
    fstp [xsi].r4Pitch
  .endif
  OCall xsi.Turn, 0, 0                                  ;Limit the pitch

  ;Direction of the movement
  KeyDown "W", VK_UP
  mov ebx, eax
  KeyDown "S", VK_DOWN
  sub ebx, eax
  cvtsi2ss xmm0, ebx
  movss r4Ahead, xmm0
  KeyDown "D", "D"
  mov ebx, eax
  KeyDown "A", "A"
  sub ebx, eax
  cvtsi2ss xmm1, ebx
  movss xmm0, r4Ahead
  .if [xsi].bPad != FALSE                               ;Left stick
    addss xmm0, [xsi].Pad.State.r4LY
    addss xmm1, [xsi].Pad.State.r4LX
  .endif
  movss xmm2, xmm0                                      ;Not faster in diagonal direction
  mulss xmm2, xmm2
  movss xmm3, xmm1
  mulss xmm3, xmm3
  addss xmm2, xmm3
  comiss xmm2, r4GmOne
  .if !CARRY?
    sqrtss xmm2, xmm2
    divss xmm0, xmm2
    divss xmm1, xmm2
  .endif
  movss r4Ahead, xmm0
  movss r4Right, xmm1
  m2m r4Speed, r4WalkSpeed, eax
  .if [xsi].bKeys[VK_SHIFT] != FALSE
    m2m r4Speed, r4RunSpeed, eax
  .endif
  .if [xsi].bPad != FALSE
    movss xmm0, [xsi].Pad.State.r4LT
    comiss xmm0, $CReal4(0.3)
    .if !CARRY?
      m2m r4Speed, r4RunSpeed, eax
    .endif
  .endif
  fld [xsi].r4Yaw
  fsincos
  fmul r4Speed
  fstp r4Cos
  fmul r4Speed
  fstp r4Sin
  fld r4Ahead
  fmul r4Sin
  fld r4Right
  fmul r4Cos
  faddp st(1), st(0)
  fstp r4WishX
  fld r4Ahead
  fmul r4Cos
  fld r4Right
  fmul r4Sin
  fsubp st(1), st(0)
  fstp r4WishZ

  ;Small time steps, so that no wall is missed
  m2m r4Left, [xsi].r4Time, eax
  .while TRUE
    movss xmm0, r4Left
    comiss xmm0, r4MzTiny
    .break .if CARRY?
    minss xmm0, r4SubStep
    movss r4Step, xmm0
    movss xmm1, r4Left
    subss xmm1, xmm0
    movss r4Left, xmm1
    mulss xmm0, r4Response
    movss r4Blend, xmm0
    movss xmm1, r4WishX
    movss xmm2, r4WishZ
    subss xmm1, [xsi].r4SpeedX
    subss xmm2, [xsi].r4SpeedZ
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    addss xmm1, [xsi].r4SpeedX
    addss xmm2, [xsi].r4SpeedZ
    movss [xsi].r4SpeedX, xmm1
    movss [xsi].r4SpeedZ, xmm2
    mulss xmm1, r4Step
    mulss xmm2, r4Step
    movss xmm3, [xsi].r4PosX
    movss xmm4, [xsi].r4PosZ

    addss xmm3, xmm1
    addss xmm4, xmm2
    fld [xsi].r4PosX
    fld [xsi].r4PosZ
    movss [xsi].r4PosX, xmm3
    movss [xsi].r4PosZ, xmm4
    OCall [xsi].Level::MazeLevel.PushOut, addr [xsi].r4PosX, addr [xsi].r4PosZ, offset PlayerBody, [xsi].r4Feet
    ;Real way of this step, zero in front of a wall
    fsubr [xsi].r4PosZ
    fmul st(0), st(0)
    fxch st(1)
    fsubr [xsi].r4PosX
    fmul st(0), st(0)
    faddp st(1), st(0)
    fsqrt
    fmul r4BobRate
    fadd [xsi].r4StepPhase
    fstp [xsi].r4StepPhase

    ;Stairs up and down, or fall
    invoke MazeFloorAt, addr [xsi].Level, addr [xsi].r4PosX, FALSE
    movss xmm1, [xsi].r4Feet
    movss xmm2, r4StairSpeed
    mulss xmm2, r4Step
    comiss xmm1, xmm0
    .if CARRY?                                          ;Up
      addss xmm1, xmm2
      minss xmm1, xmm0
      m2z [xsi].r4Falling
    .else
      movss xmm3, xmm1
      subss xmm3, xmm0
      .if [xsi].r4Falling == 0
        comiss xmm3, r4MzClimb
        .if CARRY?
          subss xmm1, xmm2
          jmp @@Down
        .endif
      .endif
      movss xmm3, r4Gravity
      mulss xmm3, r4Step
      addss xmm3, [xsi].r4Falling
      movss [xsi].r4Falling, xmm3
      mulss xmm3, r4Step
      subss xmm1, xmm3
@@Down:
      comiss xmm1, xmm0
      .if CARRY?                                        ;Reached
        movss xmm1, xmm0
        .if [xsi].r4Falling != 0
          m2z [xsi].r4Falling
          movss [xsi].r4Feet, xmm1
          OCall [xsi].Sound::SoundMixer.Play, SND_STEP, $CReal4(0.6), $CReal4(0.0), $CReal4(0.8)
          movss xmm1, [xsi].r4Feet
        .endif
      .endif
    .endif
    movss [xsi].r4Feet, xmm1
  .endw
  fld [xsi].r4StepPhase
  fsin
  fmul r4BobHeight
  fadd r4EyeHeight
  fadd [xsi].r4Feet
  fstp [xsi].r4PosY

  ;Speed for the aim of the robots, phase for the weapon, sound of a step at every multiple of Pi
  fld [xsi].r4SpeedX
  fmul st(0), st(0)
  fld [xsi].r4SpeedZ
  fmul st(0), st(0)
  faddp st(1), st(0)
  fsqrt
  fstp [xsi].Game.r4PlayerSpeed
  m2m [xsi].Game.r4Bob, [xsi].r4StepPhase, eax
  fldpi
  fdivr [xsi].r4StepPhase
  fistp sdTurn
  mov eax, sdTurn
  .if eax != [xsi].sdLastStep
    mov [xsi].sdLastStep, eax
    OCall [xsi].Sound::SoundMixer.Play, SND_STEP, $CReal4(0.28), $CReal4(0.0), $CReal4(1.0)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Macro:      AddResult
; Purpose:    Add a result of the level to the sum.
; Arguments:  Arg1: Sum.
;             Arg2: Result.

AddResult macro Sum:req, Result:req
  mov eax, [xsi].Result
  add [xsi].Sum, eax
endm

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextGame
; Purpose:    Go on after the end of a level: try it again, play the next one or start a new game.
; Arguments:  None.
; Return:     Nothing.

Method Application.NextGame, uses xbx xsi
  SetObject xsi
  .if [xsi].Game.dState == GAME_LOST
    OCall xsi.Restart
  .elseif [xsi].Game.dState == GAME_WON
    mov ebx, [xsi].dLevel
    .if ebx < LEVEL_COUNT
      for Item, <<dSumKills, Game.dKills>, <dSumRobots, Level.dRobotCount>, <dSumTaken, Level.dCrystalsTaken>, \
                 <dSumCrystals, Level.dCrystals>, <dSumFound, Level.dSecretsFound>, <dSumSecrets, Level.dSecrets>, \
                 <dSumShots, Game.dShots>, <dSumHits, Game.dHits>>
        AddResult Item
      endm
      fld [xsi].r4SumTime
      fadd [xsi].Game.r4Clock
      fstp [xsi].r4SumTime
      OCall [xsi].Game::MazeGame.KeepWeapons
      inc ebx
      OCall xsi.OpenLevel, ebx
    .else
      OCall xsi.EndGame
    .endif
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
  Scaled Size
  neg eax
  mov sdHeight, eax
  invoke CreateFont, sdHeight, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, \
                     CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, $OfsCStr("Segoe UI")
  mov [xsi].Font, xax
endm

Method Application.MakeFonts, uses xsi
  local sdHeight:SDWORD

  SetObject xsi
  invoke DpiTextUnit, [xsi].hWnd, [xsi].Camera.dSizeX, [xsi].Camera.dSizeY, MIN_WIDTH, MIN_HEIGHT
  .if eax != [xsi].dUnit || [xsi].hTextFont == 0
    mov [xsi].dUnit, eax
    invoke SelectObject, [xsi].Camera.hDC, $invoke(GetStockObject, SYSTEM_FONT) ;None of them is in use
    MakeFont hTextFont, 16                              ;Sizes at a picture height of 720
    MakeFont hBigFont, 30
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.NextPicture
; Purpose:    Advance the game, draw a picture and show it.
; Arguments:  None.
; Return:     Nothing.

Method Application.NextPicture, uses xbx xsi
  local qNow:QWORD, dValue:DWORD, bPulled:DWORD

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
  .if [xsi].dMenu != MENU_NAME
    mov [xsi].dNameTick, $32($invoke(GetTickCount))
  .endif
  .if [xsi].dMenu != MENU_NONE
    OCall [xsi].Pad::XInputPad.StopRumble
  .endif
  .if [xsi].dMenu == MENU_NONE
    fld [xsi].r8Clock
    fadd [xsi].r4Time
    fstp [xsi].r8Clock
  .endif

  ;Flickering lamps: follow a random value
  imul eax, [xsi].dRandom, 214013                       ;Linear congruential generator, constants of the C runtime library
  add eax, 2531011
  mov [xsi].dRandom, eax
  shr eax, 16
  and eax, 7FFFh                                        ;15 bits: 0..32767
  mov ecx, eax
  imul ecx, ecx
  shr ecx, 15                                           ;Square of the value, again 0..32767
  mov eax, 32768                                        ;Bright most of the time
  sub eax, ecx
  mov dValue, eax
  fild dValue
  fmul r4RandomScale
  fsub [xsi].r4Flicker
  fmul r4FlickerStep
  fadd [xsi].r4Flicker
  fstp [xsi].r4Flicker

  .if [xsi].dMenu != MENU_NONE                          ;The game waits
    fld [xsi].r4MenuTime
    fadd [xsi].r4Time
    fstp [xsi].r4MenuTime
    .if [xsi].dMenuRoot == MENU_TITLE                   ;Look around
      fld [xsi].r4Time
      fmul $CReal4(0.12)
      fadd [xsi].r4Yaw
      fstp [xsi].r4Yaw
    .endif
  .elseif [xsi].Game.dState == GAME_PLAY
    OCall xsi.MovePlayer
  .elseif [xsi].Game.dState == GAME_LOST                ;Sink to the floor
    fld $CReal4(0.16)
    fadd [xsi].r4Feet
    fsub [xsi].r4PosY
    fmul [xsi].r4Time
    fmul $CReal4(4.0)
    fadd [xsi].r4PosY
    fstp [xsi].r4PosY
  .endif
  .if [xsi].dMenu == MENU_NONE
    movzx eax, [xsi].bKeys[VK_CONTROL]
    or eax, [xsi].bTrigger
    .if [xsi].bPad != FALSE
      movss xmm0, [xsi].Pad.State.r4RT
      comiss xmm0, $CReal4(0.3)
      .if !CARRY?
        mov eax, TRUE
      .endif
    .endif
    mov bPulled, eax
    OCall [xsi].Game::MazeGame.Update, [xsi].r4Time, bPulled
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
    OCall xsi.CaptureMouse, FALSE
  .endif
  ACall xsi.OnActivate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCaptureLost
; Purpose:    Event procedure for WM_CAPTURECHANGED message. The release of the mouse button may go to
;             another window.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCaptureLost, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].bTrigger, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnCommand, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Dlg:$Obj(NeoAbout), hIcon:HICON, hAppMenu:HMENU

  SetObject xsi
  m2m hAppMenu, [xsi].Menu.hMenu, xax
  mov xax, wParam
  .if ax == IDM_EXIT
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
    xor eax, eax

  .elseif ax == IDM_RESTART
    OCall xsi.Restart
    xor eax, eax

  .elseif ax >= IDM_LEVEL_1 && ax < IDM_LEVEL_1 + LEVEL_COUNT
    movzx ebx, ax
    sub ebx, IDM_LEVEL_1 - 1
    OCall [xsi].Game::MazeGame.SetStart, ebx
    mov [xsi].dSumRobots, 0                             ;No sum of all levels at the end
    m2z [xsi].r4SumTime
    OCall xsi.OpenLevel, ebx
    xor eax, eax

  .elseif ax == IDM_MAP
    xor [xsi].bShowMap, TRUE
    mov eax, [xsi].bShowMap
    shl eax, 3                                          ;MF_CHECKED = 8
    invoke CheckMenuItem, hAppMenu, IDM_MAP, eax
    xor eax, eax

  .elseif ax == IDM_INFO
    xor [xsi].bShowInfo, TRUE
    mov eax, [xsi].bShowInfo
    shl eax, 3
    invoke CheckMenuItem, hAppMenu, IDM_INFO, eax
    xor eax, eax

  .elseif ax == IDM_SOUND
    xor [xsi].bSoundOn, TRUE
    mov eax, [xsi].bSoundOn
    shl eax, 3
    invoke CheckMenuItem, hAppMenu, IDM_SOUND, eax
    OCall [xsi].Sound::SoundMixer.Enable, [xsi].bSoundOn
    xor eax, eax

  .elseif ax == IDM_FULL_SCREEN
    OCall xsi.ToggleFullScreen
    xor eax, eax

  .elseif ax == IDM_ABOUT
    OCall xsi.ReleaseKeys
    OCall xsi.CaptureMouse, FALSE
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
; Purpose:    Event procedure for WM_ENTERMENULOOP message: the menu bar gets the keys and the mouse.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnEnterMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ReleaseKeys
  OCall xsi.CaptureMouse, FALSE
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
    OCall [xsi].Pad::XInputPad.StopRumble
    xor eax, eax                                        ;Wait for the next message
  .else
    invoke DwmFlush                                     ;Wait for the screen refresh
    .if eax != S_OK
      invoke Sleep, 10                                  ;No desktop composition
    .endif
    OCall xsi.NextPicture
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnInput
; Purpose:    Event procedure for WM_INPUT message: movement of the mouse.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnInput, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local bData[128]:BYTE, dSize:DWORD

  SetObject xsi
  mov dSize, sizeof bData
  invoke GetRawInputData, lParam, RID_INPUT, addr bData, addr dSize, sizeof RAWINPUTHEADER
  .if [xsi].bCaptured != FALSE && eax != -1 && eax != 0
    lea xcx, bData
    .if [xcx].RAWINPUTHEADER.dwType == RIM_TYPEMOUSE
      add xcx, sizeof RAWINPUTHEADER
      .if !([xcx].RAWMOUSE.usFlags & 1)                 ;Relative movement
        mov ebx, [xcx].RAWMOUSE.lLastX
        mov edi, [xcx].RAWMOUSE.lLastY
        OCall xsi.Turn, ebx, edi
      .endif
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_INPUT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Msg:MSG

  SetObject xsi
  movzx eax, BYTE ptr wParam
  mov ecx, DWORD ptr lParam
  mov [xsi].bPadUsed, FALSE                             ;The texts name the keys again
  .if eax == "A" && [xsi].bPadText != FALSE && [xsi].dMenu == MENU_NONE && [xsi].Game.dState != GAME_PLAY
    .if !(ecx & 40000000h)                              ;Not a repetition
      IfNotLess [xsi].Game.r4EndTime, $CReal4(1.0)      ;The player may still be walking with this key
        invoke PeekMessage, addr Msg, [xsi].hWnd, WM_CHAR, WM_CHAR, PM_REMOVE  ;No letter for the name
        OCall xsi.NextGame                              ;The text on the screen names button A: the key does it too
      .endif
    .endif
    xor eax, eax
    ExitMethod
  .endif
  .if [xsi].dMenu == MENU_NONE
    mov [xsi + xax].$Obj(Application).bKeys, TRUE
  .elseif eax < VK_F1 || eax > VK_F24
    .if !(ecx & 40000000h)                              ;Not a repetition
      OCall xsi.MenuKey, eax
    .endif
    xor eax, eax
    ExitMethod
  .endif
  .if !(ecx & 40000000h)                                ;Not a repetition
    .if eax == VK_F5
      .if [xsi].dMenu == MENU_NONE && [xsi].Game.dState == GAME_PLAY
        OCall xsi.SaveGame, 0
        c2m [xsi].Game.pMessage, $OfsCStr("The file can not be written"), xcx
        .if eax != FALSE
          c2m [xsi].Game.pMessage, $OfsCStr("Game saved"), xcx
        .endif
        OCall [xsi].Game::MazeGame.SetMessage, [xsi].Game.pMessage
      .endif
    .elseif eax == VK_F9
      .if [xsi].dMenu == MENU_NONE
        mov [xsi].pMenuNote, NULL
        OCall xsi.LoadGame, 0
        .if eax == FALSE && [xsi].dMenu == MENU_NONE
          OCall [xsi].Game::MazeGame.SetMessage, [xsi].pMenuNote
          mov [xsi].pMenuNote, NULL
        .endif
      .endif
    .elseif eax == "M"
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_MAP, 0
    .elseif eax == VK_F3
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_INFO, 0
    .elseif eax == VK_F4
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_SOUND, 0
    .elseif eax == VK_SPACE
      OCall [xsi].Game::MazeGame.UseDoor
    .elseif eax == VK_RETURN
      OCall xsi.NextGame
    .elseif eax >= "1" && eax <= "0" + WEAPON_COUNT
      sub eax, "1"
      OCall [xsi].Game::MazeGame.SelectWeapon, eax
    .elseif eax == VK_F2
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_RESTART, 0
    .elseif eax == VK_F11
      invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_FULL_SCREEN, 0
    .elseif eax == VK_ESCAPE
      mov [xsi].pMenuNote, NULL
      OCall xsi.OpenMenu, MENU_PAUSE
    .endif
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
; Purpose:    Event procedure for WM_LBUTTONDOWN message: use the mouse, then shoot with it, or choose
;             a row of the menu.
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
  .if [xsi].dMenu != MENU_NONE
    OCall xsi.MenuRowAt, lParam
    .if eax != -1
      mov [xsi].dMenuItem, eax
      OCall xsi.MenuChoose
    .elseif [xsi].dMenu == MENU_NAME
      invoke GetTickCount                               ;The player may still be shooting
      sub eax, [xsi].dNameTick
      .if eax > CLICK_WAIT
        OCall xsi.MenuChoose
      .endif
    .endif
  .elseif [xsi].Game.dState != GAME_PLAY
    IfNotLess [xsi].Game.r4EndTime, $CReal4(1.0)        ;The player may still be shooting
      OCall xsi.NextGame
    .endif
  .elseif [xsi].bCaptured == FALSE
    OCall xsi.CaptureMouse, TRUE
  .else
    invoke SetCapture, [xsi].hWnd                       ;The release comes to this window in any case
    mov [xsi].bTrigger, TRUE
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
  .if [xsi].bTrigger != FALSE
    mov [xsi].bTrigger, FALSE
    invoke ReleaseCapture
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
; Purpose:    Event procedure for WM_RBUTTONDOWN message: open a door or a secret wall.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnRButton, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if $32($OCall(xsi.IsInPicture, lParam)) != FALSE
    mov [xsi].bPadUsed, FALSE                           ;The texts name the keys again
    .if [xsi].dMenu == MENU_NONE && [xsi].Game.dState == GAME_PLAY
      OCall [xsi].Game::MazeGame.UseDoor
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message: no cursor while the mouse is used.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled.

Method Application.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  .if [xsi].bCaptured != FALSE && ax == HTCLIENT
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
  local bWasCaptured:DWORD

  SetObject xsi
  m2m bWasCaptured, [xsi].bCaptured, eax
  OCall xsi.CaptureMouse, FALSE
  movzx eax, WORD ptr wParam
  mov [xsi].dDpi, eax                                   ;NeoWindow: height of the caption
  .if [xsi].bRestore == FALSE
    invoke DpiFollow, [xsi].hWnd, lParam, [xsi].bFullScreen
  .endif
  invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  OCall xsi.MakeFonts                                   ;The picture may still have the same size
  OCall xsi.CaptureMouse, bWasCaptured                  ;Clip the cursor to the new client area
  xor eax, eax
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
    m2m [xsi].r4Part, r4MzOne, eax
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
; Method:     Application.Layout
; Purpose:    Adapt the picture to the area below the caption. NeoWindow calls this after each change.
; Arguments:  None.
; Return:     Nothing.

Method Application.Layout, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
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
; Method:     Application.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message: a key that is pressed together with Alt.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Msg:MSG

  SetObject xsi
  movzx eax, BYTE ptr wParam
  .if eax == VK_MENU || eax == VK_F10
    mov [xsi].bAltUsed, FALSE
  .else
    mov [xsi].bAltUsed, TRUE                            ;Alt + key does not open the menu bar
  .endif
  test DWORD ptr lParam, 20000000h                      ;Alt is pressed
  .if !ZERO? && eax == VK_RETURN && [xsi].dMenu == MENU_NONE
    test DWORD ptr lParam, 40000000h                    ;Not a repetition
    .if ZERO?
      xor [xsi].bShowAll, TRUE
    .endif
    invoke PeekMessage, addr Msg, [xsi].hWnd, WM_SYSCHAR, WM_SYSCHAR, PM_REMOVE         ;No beep
  .endif
  ;Windows needs this key too. Otherwise it opens the menu bar when Alt is released
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYDOWN, wParam, lParam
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
  .if (eax == VK_MENU || eax == VK_F10) && [xsi].bFullScreen == FALSE && [xsi].bAltUsed == FALSE
    OCall xsi.OnEnterMenu, 0, 0                         ;The menu bar gets the keys, without WM_ENTERMENULOOP
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SYSKEYUP, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message: change the weapon.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method Application.OnWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx eax, WORD ptr wParam[2]
  add eax, [xsi].sdWheel
  mov [xsi].sdWheel, eax
  .if [xsi].dMenu != MENU_NONE
    xor eax, eax
    mov [xsi].sdWheel, eax
  .endif
  .if sdword ptr eax >= WHEEL_DELTA
    mov [xsi].sdWheel, 0
    OCall [xsi].Game::MazeGame.NextWeapon, WEAPON_COUNT - 1
  .elseif sdword ptr eax <= -WHEEL_DELTA
    mov [xsi].sdWheel, 0
    OCall [xsi].Game::MazeGame.NextWeapon, 1
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OpenLevel
; Purpose:    Load a level and start it.
; Arguments:  Arg1: Number of the level, 1..LEVEL_COUNT.
; Return:     Nothing.

Method Application.OpenLevel, uses xsi, dNumber:DWORD
  SetObject xsi
  mov [xsi].bShowAll, FALSE                             ;Each level starts with the regular map
  m2m [xsi].dLevel, dNumber, eax
  .if eax == 1                                          ;New game
    xor eax, eax
    for Item, <dSumRobots, dSumKills, dSumCrystals, dSumTaken, dSumSecrets, dSumFound, dSumShots, dSumHits, r4SumTime>
      mov [xsi].Item, eax
    endm
  .endif
  OCall xsi.LoadLevel
  .if eax == FALSE
    invoke MessageBox, [xsi].hWnd, $OfsCStr("The level can not be loaded. It needs a start (^ > v <) and at most 64 x 64 cells."), \
                       offset szAppTitle, MB_OK or MB_ICONERROR
    invoke SendMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_CLOSE, 0
  .else
    lea xcx, r4Threats
    mov eax, [xsi].dLevel
    m2m [xsi].Game.r4Threat, REAL4 ptr [xcx + 4*xax - 4], edx
    OCall xsi.Restart
    invoke QueryPerformanceCounter, addr [xsi].qCounter ;No jump after loading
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
; Purpose:    Buttons of the game controller that act once per press. Most do the same as keys.
; Arguments:  None.
; Return:     Nothing.

PAD_UP              equ   1
PAD_DOWN            equ   2
PAD_LEFT            equ   4
PAD_RIGHT           equ   8

Method Application.ReadPad, uses xbx xdi xsi
  SetObject xsi
  mov edi, [xsi].Pad.State.dPressed

  ;The stick chooses once per movement
  xor ebx, ebx
  movss xmm0, [xsi].Pad.State.r4LY
  comiss xmm0, $CReal4(0.45)
  .if !CARRY?
    mov ebx, PAD_UP
  .endif
  comiss xmm0, $CReal4(-0.45)                           ;The stick has to be moved almost half way
  .if CARRY?
    mov ebx, PAD_DOWN
  .endif
  .if [xsi].dMenu == MENU_NAME && ebx == 0              ;Left and right only for the name
    movss xmm0, [xsi].Pad.State.r4LX
    comiss xmm0, $CReal4(0.45)
    .if !CARRY?
      mov ebx, PAD_RIGHT
    .endif
    comiss xmm0, $CReal4(-0.45)
    .if CARRY?
      mov ebx, PAD_LEFT
    .endif
  .endif
  mov eax, [xsi].dPadStick
  mov [xsi].dPadStick, ebx
  .if ebx == eax
    xor ebx, ebx
  .endif

  .if [xsi].dMenu != MENU_NONE
    .if (edi & XINPUT_GAMEPAD_DPAD_UP) || ebx == PAD_UP
      mov ebx, VK_UP
    .elseif (edi & XINPUT_GAMEPAD_DPAD_DOWN) || ebx == PAD_DOWN
      mov ebx, VK_DOWN
    .elseif (edi & XINPUT_GAMEPAD_DPAD_LEFT) || ebx == PAD_LEFT
      mov ebx, VK_LEFT
    .elseif (edi & XINPUT_GAMEPAD_DPAD_RIGHT) || ebx == PAD_RIGHT
      mov ebx, VK_RIGHT
    .elseif edi & XINPUT_GAMEPAD_A
      mov ebx, VK_RETURN
    .elseif edi & XINPUT_GAMEPAD_B
      mov ebx, VK_ESCAPE
    .elseif edi & XINPUT_GAMEPAD_START                  ;Go on with the game, else like A
      mov ebx, VK_RETURN
      .if [xsi].dMenu == MENU_PAUSE
        mov ebx, VK_ESCAPE
      .endif
    .endif
  .else
    xor ebx, ebx
    .if edi & XINPUT_GAMEPAD_START
      mov ebx, VK_ESCAPE
    .elseif edi & XINPUT_GAMEPAD_BACK
      mov ebx, "M"
    .elseif [xsi].Game.dState != GAME_PLAY
      .if edi & XINPUT_GAMEPAD_A
        IfNotLess [xsi].Game.r4EndTime, $CReal4(1.0)    ;The player may still be opening a door
          mov ebx, VK_RETURN
        .endif
      .endif
    .elseif edi & XINPUT_GAMEPAD_A
      mov ebx, VK_SPACE
    .elseif edi & (XINPUT_GAMEPAD_LEFT_SHOULDER or XINPUT_GAMEPAD_DPAD_LEFT)
      OCall [xsi].Game::MazeGame.NextWeapon, WEAPON_COUNT - 1
    .elseif edi & (XINPUT_GAMEPAD_RIGHT_SHOULDER or XINPUT_GAMEPAD_DPAD_RIGHT)
      OCall [xsi].Game::MazeGame.NextWeapon, 1
    .endif
  .endif
  .if ebx != 0
    OCall xsi.PadKey, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Restart
; Purpose:    Start the level again.
; Arguments:  None.
; Return:     Nothing.

Method Application.Restart, uses xsi
  SetObject xsi
  mov [xsi].dMenu, MENU_NONE
  OCall [xsi].Level::MazeLevel.Restart
  m2m [xsi].r4PosX, [xsi].Level.r4StartX, eax
  m2m [xsi].r4PosZ, [xsi].Level.r4StartZ, eax
  m2m [xsi].r4Yaw, [xsi].Level.r4StartYaw, eax
  invoke MazeFloorAt, addr [xsi].Level, addr [xsi].r4PosX, FALSE
  movss [xsi].r4Feet, xmm0
  addss xmm0, r4EyeHeight
  movss [xsi].r4PosY, xmm0
  m2z [xsi].r4Falling
  m2z [xsi].r4Pitch
  m2z [xsi].r4SpeedX
  m2z [xsi].r4SpeedZ
  m2z [xsi].r4StepPhase
  mov [xsi].sdLastStep, 0
  mov [xsi].bTrigger, FALSE
  OCall [xsi].Game::MazeGame.Restart
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShakePad
; Purpose:    Vibration of the game controller after shots and hits.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShakePad, uses xbx xdi xsi
  SetObject xsi
  mov eax, [xsi].Game.r4Flash                           ;Not negative: compare like integers
  xor ebx, ebx
  .if eax > [xsi].r4PadFlash
    inc ebx                                             ;Shot
  .endif
  mov [xsi].r4PadFlash, eax
  mov eax, [xsi].Game.r4Hurt
  .if eax > [xsi].r4PadHurt
    mov ebx, 2                                          ;Hit by a robot
  .endif
  mov [xsi].r4PadHurt, eax
  mov eax, [xsi].Game.dState
  .if eax == GAME_LOST && [xsi].dPadState == GAME_PLAY
    mov ebx, 3
  .endif
  mov [xsi].dPadState, eax
  .if [xsi].bPad != FALSE
    .if ebx == 3
      OCall [xsi].Pad::XInputPad.Rumble, $CReal4(1.5), $CReal4(1.0)
    .elseif ebx == 2
      OCall [xsi].Pad::XInputPad.Rumble, $CReal4(0.6), $CReal4(0.5)
    .elseif ebx == 1
      .if [xsi].Game.dWeapon == WEAPON_SHOTGUN
        OCall [xsi].Pad::XInputPad.Rumble, $CReal4(0.6), $CReal4(0.6)
      .else
        OCall [xsi].Pad::XInputPad.Rumble, $CReal4(0.0), $CReal4(0.35)
      .endif
    .endif
  .endif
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
  c2m WC.lpszClassName, offset szMazeApp, xax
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
  local Mi:MONITORINFO, sdWidth:SDWORD, sdHeight:SDWORD, hMonitor:HANDLE, bWasCaptured:DWORD

  SetObject xsi
  m2m bWasCaptured, [xsi].bCaptured, eax
  OCall xsi.CaptureMouse, FALSE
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
  OCall xsi.CaptureMouse, bWasCaptured                  ;Clip the cursor to the new client area
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Turn
; Purpose:    Turn the head.
; Arguments:  Arg1: Movement of the mouse to the right.
;             Arg2: Movement of the mouse down.
; Return:     Nothing.

Method Application.Turn, uses xsi, sdRight:SDWORD, sdDown:SDWORD
  SetObject xsi
  cvtsi2ss xmm0, sdRight
  cvtsi2ss xmm1, sdDown
  mulss xmm0, r4MouseSpeed
  mulss xmm1, r4MouseSpeed
  addss xmm0, [xsi].r4Yaw
  movss xmm2, [xsi].r4Pitch
  subss xmm2, xmm1
  maxss xmm2, r4PitchMin
  minss xmm2, r4PitchMax
  movss [xsi].r4Yaw, xmm0
  movss [xsi].r4Pitch, xmm2
MethodEnd
