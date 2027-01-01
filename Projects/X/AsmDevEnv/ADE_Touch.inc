; ==================================================================================================
; Title:      ADE_Touch.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Assembler Development Environment - Touch gestures.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Windows 7 touch gestures (WM_GESTURE, WM_GESTURENOTIFY). Each window sets the
;             gestures it wants in WM_GESTURENOTIFY (TouchConfig). A mouse message that Windows
;             made from a touch or pen input is recognized by TouchIsTouchMsg.
;             Editor:            pan with the finger (inertia from Windows), axis lock for mainly
;                                vertical or horizontal moves, pinch zoom around the fingers,
;                                two-finger tap = Goto Back (ADE_GotoBack.lua), press-and-tap =
;                                context menu. Selection bar and selection handles: no single
;                                finger pan, the drag arrives as mouse messages.
;             Selection handles: shown after a selection made by touch (double/triple tap, drag in
;                                the selection bar). Dragging a handle moves that end.
;             Output pane:       as the editor, two-finger tap = clear (with question).
;             Solution Manager:  pan = scroll, horizontal swipe on an item = quick menu (Remove,
;                                Properties), pinch = tree zoom, two-finger tap = collapse all but
;                                the active project, the selected item can be dragged.
;             MDI client:        two-finger swipe = next/previous window, pinch in = tile,
;                                spread = maximize, press-and-tap = Window menu.
;             MDI child caption: drag by touch to the left/right edge = half of the client area,
;                                to the bottom edge = minimize.
;             Splitters:         wider in touch mode, double tap on the main one = hide/show.
;             Toolbars:          hold on a button = tip with the keys, hold on the bar = toolbars
;                                menu. Statusbar: tap on the caret position or line count = Go to
;                                line. Editor status panel: tap = INS/OVR.
;             Menus:             higher items in touch mode.
;             Completion list:   pan = scroll, tap = insert, horizontal swipe = close.
;             Find dialog:       hold on "Find" = search backwards.
;             Setup dialog:      horizontal swipe = next/previous page.
;             Lua canvas:        events "pan" (dx, dy), "zoom" (permille), "tap2".
;             Print preview:     pinch = zoom, pan = move the page or swipe = next/previous page,
;                                two-finger tap = fit, double tap = 250 % / fit.
;             Touch mode (ADE.ini [Application] TouchMode = Auto, On, Off): larger splitters and
;             menu items. Auto = on if a touch screen is present.
; ==================================================================================================

TOUCH_MODE_AUTO       equ   0
TOUCH_MODE_ON         equ   1
TOUCH_MODE_OFF        equ   2

TGC_FREE              equ   0                           ;Pan in all directions, no gutter
TGC_NOPAN             equ   1                           ;No single finger pan (=> mouse messages)
TGC_LIST              equ   2                           ;Pan with gutter (lists, trees, dialogs)

TOUCH_SIG_MASK        equ   0FFFFFF00h
TOUCH_SIG             equ   0FF515700h                  ;MI_WP_SIGNATURE: mouse message from pen/touch

MOUSE_SPLITTER_WIDTH  equ   8                           ;Splitter width [px @ 96 dpi], like NeoSplitter
TOUCH_SPLITTER_WIDTH  equ   14                          ;Splitter width in touch mode [px @ 96 dpi]
TOUCH_MENU_EXTRA      equ   10                          ;Extra menu item height [px @ 96 dpi]
TOUCH_HANDLE_RADIUS   equ   7                           ;Selection handle radius [px @ 96 dpi]
TOUCH_HANDLE_HIT      equ   10                          ;Extra hit distance of a handle [px @ 96 dpi]
TOUCH_AXIS_LOCK       equ   8                           ;Pan before the axis is decided [px @ 96 dpi]
TOUCH_SWIPE_MIN       equ   60                          ;Swipe distance [px @ 96 dpi]
TOUCH_EDGE            equ   24                          ;Snap distance to an MDI client edge [px @ 96 dpi]
TOUCH_TIP_TIME        equ   3000                        ;Toolbar tip time [ms]

TPA_NONE              equ   0                           ;Pan axis not yet decided
TPA_VERT              equ   1
TPA_HORZ              equ   2
TPA_FREE              equ   3

TOUCH_CMD_GOTOBACK    equ   1                           ;WM_ADE_TOUCHCMD wParam
TOUCH_CMD_CLEAROUT    equ   2

;Pan state of a window that has only one instance (tree, list, client, dialog, canvas, preview)
TOUCHPAN struct
  Pos               POINT     <>                        ;Last finger position (screen)
  sdAccX            SDWORD    ?                         ;Not yet scrolled distance
  sdAccY            SDWORD    ?
  sdTotX            SDWORD    ?                         ;Distance since the begin
  sdTotY            SDWORD    ?
  dAxis             DWORD     ?                         ;TPA_xxx
  dDone             DWORD     ?                         ;Swipe already acted
  dTwo              DWORD     ?                         ;Two fingers
  hItem             HANDLE    ?                         ;Item under the finger at the begin
  dZoomFirst        DWORD     ?                         ;Finger distance at the zoom begin
  dZoomLast         DWORD     ?
  dZoomInit         DWORD     ?                         ;Zoom value at the zoom begin
TOUCHPAN ends
PTOUCHPAN typedef ptr TOUCHPAN

.data
dTouchMode          DWORD     TOUCH_MODE_AUTO
dTouchActive        DWORD     FALSE                     ;Touch metrics (mode On, or Auto + touch screen)
hTouchTip           HWND      0                         ;Tracking tooltip of the toolbars
TouchTip            TTTOOLINFO  <>
cTouchTipText       CHR       256 dup(0)
SlnPan              TOUCHPAN  <>                        ;Solution Manager tree
CcPan               TOUCHPAN  <>                        ;Completion list
MdiPan              TOUCHPAN  <>                        ;MDI client
SupPan              TOUCHPAN  <>                        ;Setup dialog
CvsPan              TOUCHPAN  <>                        ;Lua canvas
PrvPan              TOUCHPAN  <>                        ;Print preview
.code

CStr szTouchBack,     "ADE_GotoBack.lua"            ;szTouchMode etc.: ADE_Globals.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchInit
; Purpose:    Read the touch mode from ADE.ini and decide if the touch metrics are used.
; Arguments:  Arg1: -> ADE.ini file name.
; Return:     Nothing.

TouchInit proc pIniFile:PSTRING
  local cBuffer[16]:CHR

  invoke GetPrivateProfileString, addr szAppSection, addr szTouchMode, addr szTouchAuto, \
                                  addr cBuffer, lengthof cBuffer, pIniFile
  mov dTouchMode, TOUCH_MODE_AUTO
  invoke lstrcmpi, addr cBuffer, addr szTouchOn
  .if eax == 0
    mov dTouchMode, TOUCH_MODE_ON
  .else
    invoke lstrcmpi, addr cBuffer, addr szTouchOff
    .if eax == 0
      mov dTouchMode, TOUCH_MODE_OFF
    .endif
  .endif

  mov dTouchActive, FALSE
  .if dTouchMode == TOUCH_MODE_ON
    mov dTouchActive, TRUE
  .elseif dTouchMode == TOUCH_MODE_AUTO
    invoke GetSystemMetrics, SM_DIGITIZER
    .if (eax & NID_READY) && (eax & (NID_INTEGRATED_TOUCH or NID_EXTERNAL_TOUCH))
      mov dTouchActive, TRUE
    .endif
  .endif
  ret
TouchInit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchIsTouchMsg
; Purpose:    Check if the mouse message that is processed was made from a touch or pen input.
; Arguments:  None.
; Return:     eax = TRUE if touch or pen.

TouchIsTouchMsg proc
  invoke GetMessageExtraInfo
  and eax, TOUCH_SIG_MASK
  .if eax == TOUCH_SIG
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
TouchIsTouchMsg endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchConfig
; Purpose:    Set the gestures of a window (called in WM_GESTURENOTIFY).
; Arguments:  Arg1: Window HANDLE.
;             Arg2: TGC_xxx.
; Return:     Nothing.

TouchConfig proc hWnd:HWND, dKind:DWORD
  local GC[5]:GESTURECONFIG

  invoke MemZero, addr GC, 5*sizeof(GESTURECONFIG)
  mov eax, dKind
  .if eax == TGC_FREE
    mov edx, GC_PAN or GC_PAN_WITH_SINGLE_FINGER_VERTICALLY or \
             GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY or GC_PAN_WITH_INERTIA
    mov eax, GC_PAN_WITH_GUTTER
  .elseif eax == TGC_NOPAN
    mov edx, GC_PAN or GC_PAN_WITH_INERTIA
    mov eax, GC_PAN_WITH_SINGLE_FINGER_VERTICALLY or GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY or \
             GC_PAN_WITH_GUTTER
  .else
    mov edx, GC_PAN or GC_PAN_WITH_SINGLE_FINGER_VERTICALLY or \
             GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY or GC_PAN_WITH_GUTTER or GC_PAN_WITH_INERTIA
    xor eax, eax
  .endif
  lea xcx, GC
  mov [xcx + 0*sizeof(GESTURECONFIG)].GESTURECONFIG.dwID, GID_ZOOM
  mov [xcx + 0*sizeof(GESTURECONFIG)].GESTURECONFIG.dwWant, GC_ZOOM
  mov [xcx + 1*sizeof(GESTURECONFIG)].GESTURECONFIG.dwID, GID_PAN
  mov [xcx + 1*sizeof(GESTURECONFIG)].GESTURECONFIG.dwWant, edx
  mov [xcx + 1*sizeof(GESTURECONFIG)].GESTURECONFIG.dwBlock, eax
  mov [xcx + 2*sizeof(GESTURECONFIG)].GESTURECONFIG.dwID, GID_ROTATE
  mov [xcx + 2*sizeof(GESTURECONFIG)].GESTURECONFIG.dwBlock, GC_ROTATE
  mov [xcx + 3*sizeof(GESTURECONFIG)].GESTURECONFIG.dwID, GID_TWOFINGERTAP
  mov [xcx + 3*sizeof(GESTURECONFIG)].GESTURECONFIG.dwWant, GC_TWOFINGERTAP
  mov [xcx + 4*sizeof(GESTURECONFIG)].GESTURECONFIG.dwID, GID_PRESSANDTAP
  mov [xcx + 4*sizeof(GESTURECONFIG)].GESTURECONFIG.dwWant, GC_PRESSANDTAP
  invoke SetGestureConfig, hWnd, 0, 5, addr GC, sizeof(GESTURECONFIG)
  ret
TouchConfig endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchGestureInfo
; Purpose:    Get the GESTUREINFO of a WM_GESTURE message.
; Arguments:  Arg1: lParam of WM_GESTURE.
;             Arg2: -> GESTUREINFO.
; Return:     eax = FALSE if failed.

TouchGestureInfo proc lParam:LPARAM, pGI:POINTER
  invoke MemZero, pGI, sizeof(GESTUREINFO)
  mov xax, pGI
  mov [xax].GESTUREINFO.cbSize, sizeof(GESTUREINFO)
  invoke GetGestureInfo, lParam, pGI
  ret
TouchGestureInfo endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchAbs
; Purpose:    Absolute value.
; Arguments:  Arg1: Signed value.
; Return:     eax = |Arg1|.

TouchAbs proc sdValue:SDWORD
  mov eax, sdValue
  cdq
  xor eax, edx
  sub eax, edx
  ret
TouchAbs endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchAxis
; Purpose:    Decide the axis of a pan from the distance moved since the begin.
; Arguments:  Arg1, Arg2: Distance x, y [px].
; Return:     eax = TPA_xxx (TPA_NONE if the distance is still too short).

TouchAxis proc sdX:SDWORD, sdY:SDWORD
  local dAX:DWORD, dAY:DWORD

  mov dAX, $32($invoke(TouchAbs, sdX))
  mov dAY, $32($invoke(TouchAbs, sdY))
  invoke AdeScale, TOUCH_AXIS_LOCK
  mov ecx, dAX
  add ecx, dAY
  .if ecx < eax
    mov eax, TPA_NONE
  .else
    mov eax, dAX
    shl eax, 1
    mov ecx, dAY
    shl ecx, 1
    .if eax <= dAY
      mov eax, TPA_VERT                                 ;|y| >= 2*|x|
    .elseif ecx <= dAX
      mov eax, TPA_HORZ                                 ;|x| >= 2*|y|
    .else
      mov eax, TPA_FREE
    .endif
  .endif
  ret
TouchAxis endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchPanBegin
; Purpose:    Start a pan (GF_BEGIN).
; Arguments:  Arg1: -> TOUCHPAN.
;             Arg2: -> GESTUREINFO.
; Return:     Nothing.

TouchPanBegin proc uses xbx pPan:PTOUCHPAN, pGI:POINTER
  mov xbx, pPan
  invoke MemZero, xbx, sizeof(TOUCHPAN)
  mov xcx, pGI
  movsx eax, [xcx].GESTUREINFO.ptsLocation.x
  mov [xbx].TOUCHPAN.Pos.x, eax
  movsx eax, [xcx].GESTUREINFO.ptsLocation.y
  mov [xbx].TOUCHPAN.Pos.y, eax
  .if DWORD ptr [xcx].GESTUREINFO.ullArguments != 0
    mov [xbx].TOUCHPAN.dTwo, TRUE                       ;Distance between two fingers
  .endif
  ret
TouchPanBegin endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchPanMove
; Purpose:    Follow a pan: totals and axis.
; Arguments:  Arg1: -> TOUCHPAN.
;             Arg2: -> GESTUREINFO.
;             Arg3: -> POINT that receives the movement on the locked axis (0, 0 while undecided).
; Return:     eax = TPA_xxx.

TouchPanMove proc uses xbx xdi pPan:PTOUCHPAN, pGI:POINTER, pDelta:PPOINT
  local sdDX:SDWORD, sdDY:SDWORD

  mov xbx, pPan
  mov xdi, pDelta
  mov xcx, pGI
  movsx eax, [xcx].GESTUREINFO.ptsLocation.x
  mov edx, eax
  sub eax, [xbx].TOUCHPAN.Pos.x
  mov [xbx].TOUCHPAN.Pos.x, edx
  mov sdDX, eax
  add [xbx].TOUCHPAN.sdTotX, eax
  movsx eax, [xcx].GESTUREINFO.ptsLocation.y
  mov edx, eax
  sub eax, [xbx].TOUCHPAN.Pos.y
  mov [xbx].TOUCHPAN.Pos.y, edx
  mov sdDY, eax
  add [xbx].TOUCHPAN.sdTotY, eax
  .if [xbx].TOUCHPAN.dAxis == TPA_NONE
    invoke TouchAxis, [xbx].TOUCHPAN.sdTotX, [xbx].TOUCHPAN.sdTotY
    mov [xbx].TOUCHPAN.dAxis, eax
    .if eax != TPA_NONE
      m2m sdDX, [xbx].TOUCHPAN.sdTotX, eax              ;The way so far counts too
      m2m sdDY, [xbx].TOUCHPAN.sdTotY, eax
    .else
      mov sdDX, 0
      mov sdDY, 0
    .endif
  .endif
  .if [xbx].TOUCHPAN.dAxis == TPA_VERT
    mov sdDX, 0
  .elseif [xbx].TOUCHPAN.dAxis == TPA_HORZ
    mov sdDY, 0
  .endif
  m2m [xdi].POINT.x, sdDX, eax
  m2m [xdi].POINT.y, sdDY, eax
  mov eax, [xbx].TOUCHPAN.dAxis
  ret
TouchPanMove endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchSwipe
; Purpose:    Check once per pan if it is a horizontal swipe (at the end of the finger movement).
; Arguments:  Arg1: -> TOUCHPAN.
;             Arg2: -> GESTUREINFO.
; Return:     eax = 0 none, 1 swipe to the right, -1 swipe to the left.

TouchSwipe proc uses xbx pPan:PTOUCHPAN, pGI:POINTER
  local dAX:DWORD

  mov xbx, pPan
  xor eax, eax
  .if [xbx].TOUCHPAN.dDone != FALSE
    ret
  .endif
  mov xcx, pGI
  .ifBitClr [xcx].GESTUREINFO.dwFlags, GF_END or GF_INERTIA
    ret                                                 ;The fingers still move
  .endif
  mov [xbx].TOUCHPAN.dDone, TRUE
  mov dAX, $32($invoke(TouchAbs, [xbx].TOUCHPAN.sdTotX))
  invoke TouchAbs, [xbx].TOUCHPAN.sdTotY
  shl eax, 1
  .if eax > dAX
    xor eax, eax                                        ;Not mainly horizontal
    ret
  .endif
  invoke AdeScale, TOUCH_SWIPE_MIN
  .if eax > dAX
    xor eax, eax
    ret
  .endif
  mov eax, 1
  .if SDWORD ptr [xbx].TOUCHPAN.sdTotX < 0
    mov eax, -1
  .endif
  ret
TouchSwipe endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchPoints
; Purpose:    Make an lParam (screen coordinates) from the location of a gesture.
; Arguments:  Arg1: -> GESTUREINFO.
; Return:     xax = lParam.

TouchPoints proc pGI:POINTER
  mov xcx, pGI
  movzx eax, [xcx].GESTUREINFO.ptsLocation.y
  shl eax, 16
  mov ax, [xcx].GESTUREINFO.ptsLocation.x
  ret
TouchPoints endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchSplitterWidth
; Purpose:    Width of the main splitter.
; Arguments:  None.
; Return:     eax = Width [px] for dAdeDpi.

TouchSplitterWidth proc
  .if dTouchActive != FALSE
    invoke AdeScale, TOUCH_SPLITTER_WIDTH
  .else
    invoke AdeScale, MOUSE_SPLITTER_WIDTH
  .endif
  ret
TouchSplitterWidth endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchTipTimer
; Purpose:    Hide the toolbar tip (timer procedure).

TouchTipTimer proc hWnd:HWND, uMsg:DWORD, xEvent:UINT_PTR, dTime:DWORD
  ANNOTATION use:hWnd uMsg dTime
  invoke KillTimer, NULL, xEvent
  .if hTouchTip != 0
    invoke SendMessage, hTouchTip, TTM_TRACKACTIVATE, FALSE, addr TouchTip
  .endif
  ret
TouchTipTimer endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchTipShow
; Purpose:    Show a tip for some seconds (there is no hover with a finger).
; Arguments:  Arg1: -> Text.
;             Arg2, Arg3: Position (screen).
; Return:     Nothing.

TouchTipShow proc pText:PSTRING, sdX:SDWORD, sdY:SDWORD
  .if hTouchTip == 0
    invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("tooltips_class32"), NULL, \
                           WS_POPUP or TTS_NOPREFIX or TTS_ALWAYSTIP, \
                           CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, \
                           $ObjTmpl(Application).hWnd, NULL, hInstance, NULL
    mov hTouchTip, xax
    .if xax == 0
      ret
    .endif
    invoke MemZero, addr TouchTip, sizeof(TTTOOLINFO)
    mov TouchTip.cbSize, sizeof(TTTOOLINFO)
    mov TouchTip.uFlags, TTF_TRACK or TTF_ABSOLUTE
    m2m TouchTip.hwnd, $ObjTmpl(Application).hWnd, xax
    mov TouchTip.uId, 1
    lea xax, cTouchTipText
    mov TouchTip.lpszText, xax
    invoke SendMessage, hTouchTip, TTM_ADDTOOL, 0, addr TouchTip
    invoke AdeScale, 400
    invoke SendMessage, hTouchTip, TTM_SETMAXTIPWIDTH, 0, xax
  .endif
  invoke StrCCopy, addr cTouchTipText, pText, lengthof cTouchTipText - 1
  invoke SendMessage, hTouchTip, TTM_UPDATETIPTEXT, 0, addr TouchTip
  movzx eax, WORD ptr sdY
  shl eax, 16
  mov ax, WORD ptr sdX
  invoke SendMessage, hTouchTip, TTM_TRACKPOSITION, 0, xax
  invoke SendMessage, hTouchTip, TTM_TRACKACTIVATE, TRUE, addr TouchTip
  invoke SetTimer, NULL, 0, TOUCH_TIP_TIME, offset TouchTipTimer
  ret
TouchTipShow endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchDone
; Purpose:    Release the touch resources.
; Arguments:  None.
; Return:     Nothing.

TouchDone proc
  .if hTouchTip != 0
    invoke DestroyWindow, hTouchTip
    mov hTouchTip, 0
  .endif
  ret
TouchDone endp

; ==================================================================================================
;    Editor
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandlePos
; Purpose:    Position of a selection end in the View.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> LOCATION.
;             Arg3: -> POINT that receives x and the bottom of the text line (client coordinates).
; Return:     eax = FALSE if the location is not visible.

TouchHandlePos proc uses xbx xdi xsi pView:POINTER, pLoc:POINTER, pPt:PPOINT
  local Loc:LOCATION, Saved:LOCATION, dPosX:DWORD

  mov xsi, pView
  mov xbx, [xsi].$Obj(EditorView).pEditor
  mov xdi, [xsi].$Obj(EditorView).pResources
  mov xax, pLoc
  m2m Loc.dCharIndex, [xax].LOCATION.dCharIndex, ecx
  m2m Loc.dLineIndex, [xax].LOCATION.dLineIndex, ecx
  invoke HorzIndex2Pos, xbx, Loc.dCharIndex, Loc.dLineIndex
  .if [xsi].$Obj(EditorView).pWrapTab != NULL
    mov dPosX, eax
    invoke EvWrapLocRow, xsi, Loc.dLineIndex, Loc.dCharIndex  ;ecx = Column of the row begin
    mov eax, dPosX
    sub eax, ecx
  .endif
  sub eax, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex
  .if SIGN?
    xor eax, eax
    ret
  .endif
  .if eax > [xsi].$Obj(EditorView).dCharMaxPartVis
    xor eax, eax
    ret
  .endif
  mul [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x
  add eax, [xsi].$Obj(EditorView).TextRect.left
  mov dPosX, eax

  ;Row: CaretVertIndex works on the caret location
  s2s Saved, [xsi].$Obj(EditorView).CaretLocation, xax, xcx
  s2s [xsi].$Obj(EditorView).CaretLocation, Loc, xax, xcx
  OCall xsi::EditorView.CaretVertIndex
  s2s [xsi].$Obj(EditorView).CaretLocation, Saved, xcx, xdx
  .if eax == -1
    xor eax, eax
    ret
  .endif
  inc eax
  mul [xdi].$Obj(EditorResources).dLineHeight
  add eax, [xsi].$Obj(EditorView).TextRect.top          ;Bottom of the text line
  mov xcx, pPt
  mov [xcx].POINT.y, eax
  mov eax, dPosX
  mov [xcx].POINT.x, eax
  mov eax, TRUE
  ret
TouchHandlePos endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchPtNear
; Purpose:    Check if two points are close to each other.
; Arguments:  Arg1, Arg2: -> POINTs.
;             Arg3: Distance.
; Return:     eax = TRUE if |dx| and |dy| <= distance.

TouchPtNear proc uses xbx pA:PPOINT, pB:PPOINT, dDist:DWORD
  mov xbx, pA
  mov xcx, pB
  mov eax, [xbx].POINT.x
  sub eax, [xcx].POINT.x
  invoke TouchAbs, eax
  .if eax > dDist
    xor eax, eax
    ret
  .endif
  mov xcx, pB
  mov eax, [xbx].POINT.y
  sub eax, [xcx].POINT.y
  invoke TouchAbs, eax
  .if eax > dDist
    xor eax, eax
  .else
    mov eax, TRUE
  .endif
  ret
TouchPtNear endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandleHit
; Purpose:    Check if a point is on a selection handle. Sets EditorView.sdHandleDy (handle center
;             to the middle of its text line).
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> POINT (client coordinates).
; Return:     eax = 0 none, 1 handle of the selection begin, 2 handle of the selection end.

TouchHandleHit proc uses xsi pView:POINTER, pPt:PPOINT
  local BegLoc:LOCATION, EndLoc:LOCATION, HPt:POINT, dR:DWORD, dHit:DWORD

  mov xsi, pView
  xor eax, eax
  .ifBitClr [xsi].$Obj(EditorView).dFlags, EVF_TOUCH_HANDLES
    ret
  .endif
  invoke EvTdSelRange, [xsi].$Obj(EditorView).pEditor, addr BegLoc, addr EndLoc
  .if eax == FALSE
    ret
  .endif
  mov dR, $32($invoke(AdeScale, TOUCH_HANDLE_RADIUS))
  invoke AdeScale, TOUCH_HANDLE_HIT
  add eax, dR
  mov dHit, eax
  mov xax, [xsi].$Obj(EditorView).pResources
  mov eax, [xax].$Obj(EditorResources).dLineHeight
  shr eax, 1
  add eax, dR
  mov [xsi].$Obj(EditorView).sdHandleDy, eax

  invoke TouchHandlePos, xsi, addr EndLoc, addr HPt
  .if eax != FALSE
    mov eax, dR
    add HPt.y, eax                                      ;Center of the handle
    invoke TouchPtNear, pPt, addr HPt, dHit
    .if eax != FALSE
      mov eax, 2
      ret
    .endif
  .endif
  invoke TouchHandlePos, xsi, addr BegLoc, addr HPt
  .if eax != FALSE
    mov eax, dR
    add HPt.y, eax
    invoke TouchPtNear, pPt, addr HPt, dHit
    .if eax != FALSE
      mov eax, 1
      ret
    .endif
  .endif
  xor eax, eax
  ret
TouchHandleHit endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandleDraw
; Purpose:    Draw one selection handle: a bar along the text line and a circle below it.
; Arguments:  Arg1: -> EditorView.
;             Arg2: DC (pen and brush selected).
;             Arg3: -> LOCATION.
;             Arg4: Radius [px].
; Return:     Nothing.

TouchHandleDraw proc uses xsi pView:POINTER, hDC:HDC, pLoc:POINTER, dR:DWORD
  local Pt:POINT, sdTop:SDWORD, sdBottom:SDWORD

  mov xsi, pView
  invoke TouchHandlePos, xsi, pLoc, addr Pt
  .if eax != FALSE
    mov xax, [xsi].$Obj(EditorView).pResources
    mov ecx, Pt.y
    sub ecx, [xax].$Obj(EditorResources).dLineHeight
    mov sdTop, ecx
    invoke MoveToEx, hDC, Pt.x, sdTop, NULL
    invoke LineTo, hDC, Pt.x, Pt.y
    mov eax, Pt.x
    sub eax, dR
    mov ecx, Pt.x
    add ecx, dR
    mov sdTop, ecx                                      ;Right
    mov ecx, dR
    shl ecx, 1
    add ecx, Pt.y
    mov sdBottom, ecx
    invoke Ellipse, hDC, eax, Pt.y, sdTop, sdBottom
  .endif
  ret
TouchHandleDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandlesDraw
; Purpose:    Draw the selection handles (EditorView.OnPaint, after the back buffer was copied).
; Arguments:  Arg1: -> EditorView.
;             Arg2: Paint DC.
; Return:     Nothing.

TouchHandlesDraw proc uses xsi pView:POINTER, hDC:HDC
  local BegLoc:LOCATION, EndLoc:LOCATION, dR:DWORD, dPenW:DWORD
  local hPen:HPEN, hOldPen:HPEN, hOldBrush:HBRUSH

  mov xsi, pView
  .ifBitClr [xsi].$Obj(EditorView).dFlags, EVF_TOUCH_HANDLES
    ret
  .endif
  invoke EvTdSelRange, [xsi].$Obj(EditorView).pEditor, addr BegLoc, addr EndLoc
  .if eax == FALSE
    ret
  .endif
  mov dR, $32($invoke(AdeScale, TOUCH_HANDLE_RADIUS))
  mov dPenW, $32($invoke(AdeScale, 2))
  invoke GetSysColor, COLOR_HIGHLIGHT
  invoke CreatePen, PS_SOLID, dPenW, eax
  mov hPen, xax
  mov hOldPen, $invoke(SelectObject, hDC, hPen)
  invoke GetSysColorBrush, COLOR_HIGHLIGHT
  mov hOldBrush, $invoke(SelectObject, hDC, xax)
  invoke TouchHandleDraw, xsi, hDC, addr BegLoc, dR
  invoke TouchHandleDraw, xsi, hDC, addr EndLoc, dR
  invoke SelectObject, hDC, hOldBrush
  invoke SelectObject, hDC, hOldPen
  invoke DeleteObject, hPen
  ret
TouchHandlesDraw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandlesHide
; Purpose:    Remove the selection handles (keyboard, mouse, selection gone).
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

TouchHandlesHide proc uses xsi pView:POINTER
  mov xsi, pView
  .ifBitSet [xsi].$Obj(EditorView).dFlags, EVF_TOUCH_HANDLES
    BitClr [xsi].$Obj(EditorView).dFlags, EVF_TOUCH_HANDLES
    invoke InvalidateRect, [xsi].$Obj(EditorView).hWnd, NULL, FALSE
  .endif
  ret
TouchHandlesHide endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandlesUpdate
; Purpose:    After a button up: a selection made by touch gets handles, otherwise they go.
; Arguments:  Arg1: -> EditorView.
; Return:     Nothing.

TouchHandlesUpdate proc uses xsi pView:POINTER
  local BegLoc:LOCATION, EndLoc:LOCATION

  mov xsi, pView
  BitClr [xsi].$Obj(EditorView).dFlags, EVF_HANDLE_DRAG
  invoke TouchIsTouchMsg
  .if eax != FALSE
    invoke EvTdSelRange, [xsi].$Obj(EditorView).pEditor, addr BegLoc, addr EndLoc
  .endif
  .if eax != FALSE
    BitSet [xsi].$Obj(EditorView).dFlags, EVF_TOUCH_HANDLES
    invoke InvalidateRect, [xsi].$Obj(EditorView).hWnd, NULL, FALSE
  .else
    invoke TouchHandlesHide, xsi
  .endif
  ret
TouchHandlesUpdate endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandleGrab
; Purpose:    Button down on a selection handle (EditorView.OnLButtonDown): the other end becomes the
;             anchor of the selection and the finger position is moved to the text line.
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> lParam of the button down (changed).
; Return:     eax = 0 if no handle was hit, otherwise 1 or 2.

TouchHandleGrab proc uses xbx xsi pView:POINTER, pLParam:POINTER
  local Pt:POINT, BegLoc:LOCATION, EndLoc:LOCATION, dHit:DWORD

  mov xsi, pView
  mov dHit, 0
  .ifBitClr [xsi].$Obj(EditorView).dFlags, EVF_TOUCH_HANDLES
    xor eax, eax
    ret
  .endif
  invoke TouchIsTouchMsg
  .if eax != FALSE
    mov xax, pLParam
    mov xax, [xax]
    movsx ecx, ax
    mov Pt.x, ecx
    shr eax, 16
    movsx ecx, ax
    mov Pt.y, ecx
    invoke TouchHandleHit, xsi, addr Pt
    mov dHit, eax
  .endif
  .if dHit == 0
    invoke TouchHandlesHide, xsi                        ;A click elsewhere ends the handles
    xor eax, eax
    ret
  .endif

  mov xbx, [xsi].$Obj(EditorView).pEditor
  invoke EvTdSelRange, xbx, addr BegLoc, addr EndLoc
  .if dHit == 1
    s2s [xbx].$Obj(Editor).SelectionFst, EndLoc, xax, xcx
  .else
    s2s [xbx].$Obj(Editor).SelectionFst, BegLoc, xax, xcx
  .endif
  BitSet [xsi].$Obj(EditorView).dFlags, EVF_HANDLE_DRAG
  ;The finger is below the text: move the position to the text line
  mov eax, Pt.y
  sub eax, [xsi].$Obj(EditorView).sdHandleDy
  and eax, 0FFFFh
  shl eax, 16
  mov ecx, Pt.x
  and ecx, 0FFFFh
  or eax, ecx
  mov xcx, pLParam
  mov [xcx], xax
  mov eax, dHit
  ret
TouchHandleGrab endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchHandleMove
; Purpose:    While a handle is dragged, the finger position is moved to the text line
;             (EditorView.OnMouseMove).
; Arguments:  Arg1: -> EditorView.
;             Arg2: -> lParam (changed).
; Return:     Nothing.

TouchHandleMove proc uses xsi pView:POINTER, pLParam:POINTER
  mov xsi, pView
  .ifBitSet [xsi].$Obj(EditorView).dFlags, EVF_HANDLE_DRAG
    mov xcx, pLParam
    mov xax, [xcx]
    movzx edx, ax                                       ;x
    shr eax, 16
    movsx eax, ax
    sub eax, [xsi].$Obj(EditorView).sdHandleDy
    and eax, 0FFFFh
    shl eax, 16
    or eax, edx
    mov [xcx], xax
  .endif
  ret
TouchHandleMove endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchScrollHorz
; Purpose:    Scroll a View horizontally.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Columns (positive: the content moves to the right = towards column 0).
; Return:     eax = Non zero if scrolled.

TouchScrollHorz proc uses xbx xsi pView:POINTER, sdCols:SDWORD
  mov xsi, pView
  mov edx, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex
  sub edx, sdCols
  mov xcx, [xsi].$Obj(EditorView).pEditor
  mov ecx, [xcx].$Obj(Editor).dMaxLineCharCount
  dec ecx
  .if SDWORD ptr edx > SDWORD ptr ecx
    mov edx, ecx
  .endif
  .if SDWORD ptr edx < 0
    xor edx, edx
  .endif
  mov eax, [xsi].$Obj(EditorView).FirstVisChar.dCharIndex
  .if SDWORD ptr edx > SDWORD ptr eax
    sub edx, eax
    OCall xsi::EditorView.ScrollPageRight, edx
  .elseif SDWORD ptr edx < SDWORD ptr eax
    sub eax, edx
    OCall xsi::EditorView.ScrollPageLeft, eax
  .else
    xor eax, eax
  .endif
  ret
TouchScrollHorz endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchScrollVert
; Purpose:    Scroll a View by visible lines.
; Arguments:  Arg1: -> EditorView.
;             Arg2: Lines (positive: the content moves down = earlier lines).
; Return:     eax = Non zero if scrolled.

TouchScrollVert proc uses xsi pView:POINTER, sdLines:SDWORD
  mov xsi, pView
  mov eax, sdLines
  .if SDWORD ptr eax > 0
    OCall xsi::EditorView.ScrollVisPageUp, eax
  .elseif SDWORD ptr eax < 0
    neg eax
    OCall xsi::EditorView.ScrollVisPageDown, eax
  .endif
  ret
TouchScrollVert endp

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnGestureNotify
; Purpose:    Event procedure for WM_GESTURENOTIFY: select the gestures for the touched point.
;             In the selection bar and on a selection handle, a single finger does not pan: the
;             drag arrives as mouse messages (line selection, handle drag).
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> GESTURENOTIFYSTRUCT).
; Return:     eax = Zero.

Method EditorView.OnGestureNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pt:POINT, dKind:DWORD

  SetObject xsi
  mov xax, lParam
  movsx ecx, [xax].GESTURENOTIFYSTRUCT.ptsLocation.x
  mov Pt.x, ecx
  movsx ecx, [xax].GESTURENOTIFYSTRUCT.ptsLocation.y
  mov Pt.y, ecx
  invoke ScreenToClient, [xsi].hWnd, addr Pt
  mov dKind, TGC_FREE
  mov eax, Pt.x
  .if SDWORD ptr eax < [xsi].TextRect.left
    mov dKind, TGC_NOPAN                                ;Selection bar: drag selects lines
  .else
    invoke TouchHandleHit, xsi, addr Pt
    .if eax != 0
      mov dKind, TGC_NOPAN                              ;Selection handle: drag moves it
    .endif
  .endif
  invoke TouchConfig, [xsi].hWnd, dKind
  invoke DefWindowProc, [xsi].hWnd, WM_GESTURENOTIFY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     EditorView.OnGesture
; Purpose:    Event procedure for WM_GESTURE message.
;             Pan:        the text follows the finger (lines and columns), inertia from Windows.
;                         A mainly vertical or horizontal move is locked to that axis.
;             Zoom:       font zoom (like Window > Zoom), the line under the fingers stays there.
;             Two-finger tap: Goto Back (ADE_GotoBack.lua), in the output pane: clear.
;             Press-and-tap:  context menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter. lParam = info HANDLE identifying the gesture command
; Return:     eax = Zero if handled.
; Link:       https://docs.microsoft.com/en-us/windows/win32/wintouch/improving-the-single-finger-panning-experience

Method EditorView.OnGesture, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, Pt:POINT, Delta:POINT, dRedraw:DWORD, dHandled:DWORD, dDist:DWORD
  local dCmd:DWORD

  SetObject xsi
  mov dRedraw, 0
  mov dHandled, FALSE
  invoke TouchGestureInfo, lParam, addr GI
  .if eax == FALSE
    invoke DefWindowProc, [xsi].hWnd, WM_GESTURE, wParam, lParam
    ExitMethod
  .endif
  mov xdi, [xsi].pResources
  movsx eax, GI.ptsLocation.x
  mov Pt.x, eax
  movsx eax, GI.ptsLocation.y
  mov Pt.y, eax

  mov eax, GI.dwID
  .if eax == GID_PAN
    .ifBitSet GI.dwFlags, GF_BEGIN
      s2s [xsi].GesturePanPos, Pt, xax, xcx
      xor eax, eax
      mov [xsi].sdPanAccX, eax
      mov [xsi].sdPanAccY, eax
      mov [xsi].sdPanTotX, eax
      mov [xsi].sdPanTotY, eax
      mov [xsi].dPanAxis, TPA_NONE
    .else
      mov eax, Pt.x
      sub eax, [xsi].GesturePanPos.x
      mov Delta.x, eax
      add [xsi].sdPanTotX, eax
      mov eax, Pt.y
      sub eax, [xsi].GesturePanPos.y
      mov Delta.y, eax
      add [xsi].sdPanTotY, eax
      s2s [xsi].GesturePanPos, Pt, xax, xcx
      .if [xsi].dPanAxis == TPA_NONE
        invoke TouchAxis, [xsi].sdPanTotX, [xsi].sdPanTotY
        mov [xsi].dPanAxis, eax
        m2m Delta.x, [xsi].sdPanTotX, eax               ;The way so far counts too
        m2m Delta.y, [xsi].sdPanTotY, eax
      .endif
      .if [xsi].dPanAxis != TPA_NONE
        .if [xsi].dPanAxis == TPA_VERT
          mov Delta.x, 0
        .elseif [xsi].dPanAxis == TPA_HORZ
          mov Delta.y, 0
        .endif
        ;Lines
        mov ecx, [xdi].$Obj(EditorResources).dLineHeight
        .if ecx == 0
          inc ecx
        .endif
        mov eax, Delta.y
        add eax, [xsi].sdPanAccY
        cdq
        idiv ecx                                        ;eax = lines, edx = rest
        mov [xsi].sdPanAccY, edx
        .if eax != 0
          invoke TouchScrollVert, xsi, eax              ;Finger down => earlier lines
          add dRedraw, eax
        .endif
        ;Columns
        mov ecx, [xdi].$Obj(EditorResources).EditorTextRegular.FontMetric.x
        .if ecx == 0
          inc ecx
        .endif
        mov eax, Delta.x
        add eax, [xsi].sdPanAccX
        cdq
        idiv ecx
        mov [xsi].sdPanAccX, edx
        .if eax != 0
          invoke TouchScrollHorz, xsi, eax              ;Finger right => towards column 0
          add dRedraw, eax
        .endif
      .endif
    .endif
    mov dHandled, TRUE

  .elseif eax == GID_ZOOM
    mov eax, DWORD ptr GI.ullArguments                  ;Distance between the fingers
    mov dDist, eax
    .ifBitSet GI.dwFlags, GF_BEGIN
      mov [xsi].dGestureZoomFirst, eax
      mov [xsi].dGestureZoomLast, eax
      m2m [xdi].$Obj(EditorResources).dInitZoomFactor, [xdi].$Obj(EditorResources).dZoomFactor, edx
      ;Anchor: the visible line under the fingers
      OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex
      invoke ScreenToClient, [xsi].hWnd, addr Pt
      mov eax, Pt.y
      sub eax, [xsi].TextRect.top
      .if SDWORD ptr eax < 0
        xor eax, eax
      .endif
      mov [xsi].dZoomAnchorY, eax
      mov ecx, [xdi].$Obj(EditorResources).dLineHeight
      .if ecx == 0
        inc ecx
      .endif
      xor edx, edx
      div ecx
      .if [xsi].pWrapTab != NULL
        ;Word wrap: the rows change with the font size => keep the text location
        invoke EvWrapVert2Row, xsi, eax
        mov [xsi].dWrapZoomLine, eax
        mov eax, edx
        invoke EvWrapRowText, xsi, [xsi].dWrapZoomLine, eax
        mov [xsi].dWrapZoomChar, eax
      .else
        add eax, [xsi].dFirstVisLineCount
        mov [xsi].dZoomAnchorVis, eax
      .endif
    .elseif eax != [xsi].dGestureZoomLast && [xsi].dGestureZoomFirst != 0
      mov [xsi].dGestureZoomLast, eax
      invoke MulDiv, [xdi].$Obj(EditorResources).dInitZoomFactor, dDist, [xsi].dGestureZoomFirst
      .if SDWORD ptr eax < ZOOM_FACTOR_MIN
        mov eax, ZOOM_FACTOR_MIN
      .elseif SDWORD ptr eax > ZOOM_FACTOR_MAX
        mov eax, ZOOM_FACTOR_MAX
      .endif
      .if eax != [xdi].$Obj(EditorResources).dZoomFactor
        OCall xdi::EditorResources.Zoom, eax
        .if eax != FALSE
          ;All Editors of this file type follow (like Window > Zoom)
          mov xax, [xsi].pOwner
          mov xcx, [xax].$Obj(EditorDisplay).pOwner
          OCall [xcx].$Obj(Editor).pOwner::ClientWnd.UpdateEditors
          ;The anchor line stays below the fingers
          OCall xsi.GetCodeData, [xsi].FirstVisChar.dLineIndex
          .if [xsi].pWrapTab != NULL
            invoke EvWrapLocRow, xsi, [xsi].dWrapZoomLine, [xsi].dWrapZoomChar
            mov [xsi].dZoomAnchorVis, eax
          .endif
          mov ecx, [xdi].$Obj(EditorResources).dLineHeight
          .if ecx == 0
            inc ecx
          .endif
          mov eax, [xsi].dZoomAnchorY
          xor edx, edx
          div ecx
          mov ecx, [xsi].dZoomAnchorVis
          sub ecx, eax
          .if SIGN?
            xor ecx, ecx
          .endif
          mov eax, [xsi].dFirstVisLineCount
          .if [xsi].pWrapTab != NULL
            mov eax, [xsi].dWrapTop
          .endif
          sub eax, ecx                                  ;> 0 => earlier lines
          .if eax != 0
            invoke TouchScrollVert, xsi, eax
          .endif
          mov dRedraw, 2                                ;Everything
        .endif
      .endif
    .endif
    mov dHandled, TRUE

  .elseif eax == GID_TWOFINGERTAP
    mov dCmd, TOUCH_CMD_GOTOBACK
    lea xax, $ObjTmpl(Application).OutEditorResources
    .if xax == [xsi].pResources
      mov dCmd, TOUCH_CMD_CLEAROUT                      ;Output pane
    .endif
    invoke PostMessage, $ObjTmpl(Application).hWnd, WM_ADE_TOUCHCMD, dCmd, 0
    mov dHandled, TRUE

  .elseif eax == GID_PRESSANDTAP
    .ifBitSet GI.dwFlags, GF_BEGIN
      invoke TouchPoints, addr GI
      invoke PostMessage, [xsi].hWnd, WM_CONTEXTMENU, [xsi].hWnd, xax
    .endif
    mov dHandled, TRUE
  .endif

  .if dRedraw != 0
    mov xax, [xsi].pOwner
    .if dRedraw == 2
      invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, \
                           RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
    .else
      ;The content was moved by ScrollContent => paint only the exposed parts now
      invoke RedrawWindow, [xax].$Obj(EditorDisplay).hWnd, NULL, 0, RDW_UPDATENOW or RDW_ALLCHILDREN
    .endif
    ;Set the caret only if this is the active MDI child
    mov xbx, [xsi].pEditor
    mov xcx, [xbx].$Obj(Editor).pOwner
    invoke SendMessage, [xcx].$Obj(ClientWnd).hWnd, WM_MDIGETACTIVE, 0, 0
    .if xax == [xbx].$Obj(Editor).hWnd
      OCall xsi.CaretSet
    .endif
  .endif

  .if dHandled != FALSE
    invoke CloseGestureInfoHandle, lParam               ;A handled gesture handle must be closed
    xor eax, eax
  .else
    invoke DefWindowProc, [xsi].hWnd, WM_GESTURE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchRunScript
; Purpose:    Run a script of the ADE Scripts folder.
; Arguments:  Arg1: -> Application.
;             Arg2: -> File name (without the folder).
; Return:     Nothing.

TouchRunScript proc uses xbx xsi pApp:POINTER, pName:PSTRING
  local cName[ADE_PATH_CHARS]:CHR, cFull[ADE_PATH_CHARS]:CHR

  mov xsi, pApp
  invoke StrCopy, addr cName, $OfsCStr("$(AdeDir)\Scripts\")
  invoke StrCat, addr cName, pName
  invoke AdePathExpand, addr cName, addr cFull, lengthof cFull
  OCall [xsi].$Obj(Application).ScriptHost::ScriptEngine.FileLoad, addr cFull
  .if xax != NULL
    OCall [xsi].$Obj(Application).ScriptHost::ScriptEngine.Execute
    invoke SendMessage, [xsi].$Obj(Application).hWnd, WM_SETREDRAW, TRUE, 0
    invoke RedrawWindow, [xsi].$Obj(Application).hWnd, NULL, NULL, \
                         RDW_ERASE or RDW_INVALIDATE or RDW_UPDATENOW or RDW_ALLCHILDREN
  .else
    invoke AppMsgBox, [xsi].$Obj(Application).hWnd, MSG_SCRIPT_LOAD_FAIL, NULL, MB_OK or MB_ICONERROR
  .endif
  ret
TouchRunScript endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnTouchCmd
; Purpose:    Event procedure for WM_ADE_TOUCHCMD: a gesture command, posted to run outside of the
;             gesture message.
; Arguments:  Arg1: TOUCH_CMD_xxx.
;             Arg2: Not used.
; Return:     eax = Zero.

Method Application.OnTouchCmd, uses xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:lParam

  SetObject xsi
  mov xax, wParam
  .if eax == TOUCH_CMD_GOTOBACK
    invoke TouchRunScript, xsi, addr szTouchBack
  .elseif eax == TOUCH_CMD_CLEAROUT
    invoke AppMsgBox, [xsi].hWnd, MSG_TOUCH_CLEAROUT, NULL, MB_YESNO or MB_ICONQUESTION
    .if eax == IDYES
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_OUTPUT_CLEAR, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; ==================================================================================================
;    Solution Manager
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchSlnQuick
; Purpose:    Quick menu of a tree item after a horizontal swipe: Properties and Remove.
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Tree HWND.
;             Arg3: HTREEITEM.
; Return:     Nothing.

TouchSlnQuick proc uses xbx xdi pSlnMgr:POINTER, hTree:HWND, hItem:HTREEITEM
  local hMenu:HMENU, Rct:RECT, dProps:DWORD, dRemove:DWORD, pProps:POINTER, pRemove:POINTER

  mov xbx, pSlnMgr
  OCall xbx::SolutionManager.GetItemData, hItem
  .if xax == NULL
    ret
  .endif
  mov ecx, [xax].PROJECTITEM.dType
  .if ecx == PIT_FILE
    mov dProps, IDM_PROJ_FILE_PROPERTIES
    mov dRemove, IDM_PROJ_FILE_REMOVE
    mov xax, $OfsCStr("$127")
    mov pProps, xax
    mov xax, $OfsCStr("$128")
    mov pRemove, xax
  .elseif ecx == PIT_COMMAND
    mov dProps, IDM_PROJ_CMD_PROPERTIES
    mov dRemove, IDM_PROJ_CMD_REMOVE
    mov xax, $OfsCStr("$127")
    mov pProps, xax
    mov xax, $OfsCStr("$128")
    mov pRemove, xax
  .elseif ecx == PIT_SCRIPT
    mov dProps, IDM_PROJ_SCP_PROPERTIES
    mov dRemove, IDM_PROJ_SCP_REMOVE
    mov xax, $OfsCStr("$127")
    mov pProps, xax
    mov xax, $OfsCStr("$128")
    mov pRemove, xax
  .elseif ecx == PIT_PROJECT
    mov dProps, IDM_PROJ_EDIT
    mov dRemove, IDM_PROJ_REMOVE
    mov xax, $OfsCStr("$115")
    mov pProps, xax
    mov xax, $OfsCStr("$158")
    mov pRemove, xax
  .elseif ecx == PIT_GROUP
    mov dProps, IDM_PROJ_GROUP_EDIT
    mov dRemove, IDM_PROJ_GROUP_DELETE
    mov xax, $OfsCStr("$119")
    mov pProps, xax
    mov xax, $OfsCStr("$118")
    mov pRemove, xax
  .else
    ret                                                 ;Solution
  .endif

  ;The commands act on the selected item
  invoke SendMessage, hTree, TVM_SELECTITEM, TVGN_CARET, hItem
  mov hMenu, $invoke(CreatePopupMenu)
  invoke AppendMenu, hMenu, MF_STRING, dProps, pProps   ;"$nnn" is converted by NeoMenu
  invoke AppendMenu, hMenu, MF_STRING, dRemove, pRemove
  mov xax, hItem
  mov POINTER ptr Rct, xax
  invoke SendMessage, hTree, TVM_GETITEMRECT, TRUE, addr Rct
  invoke MapWindowPoints, hTree, HWND_DESKTOP, addr Rct, 2
  invoke TrackPopupMenuEx, hMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON, \
                           Rct.right, Rct.top, $ObjTmpl(Application).hWnd, NULL
  invoke PostMessage, $ObjTmpl(Application).hWnd, WM_NULL, 0, 0
  invoke DestroyMenu, hMenu
  ret
TouchSlnQuick endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchSlnCollapse
; Purpose:    Collapse all projects except the active one, and its groups except the group of the
;             selected item (two-finger tap).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2: Tree HWND.
; Return:     Nothing.

TouchSlnCollapse proc uses xbx xdi xsi pSlnMgr:POINTER, hTree:HWND
  local hActive:HTREEITEM, hGroup:HTREEITEM, hRoot:HTREEITEM

  mov xbx, pSlnMgr
  mov hActive, $OCall(xbx::SolutionManager.GetCaretProject)
  mov hGroup, $OCall(xbx::SolutionManager.GetCaretGroup)
  mov hRoot, $invoke(SendMessage, hTree, TVM_GETNEXTITEM, TVGN_ROOT, 0)
  .if xax == 0
    ret
  .endif
  invoke SendMessage, hTree, TVM_GETNEXTITEM, TVGN_CHILD, hRoot
  .while xax != 0
    mov xsi, xax
    .if xsi != hActive
      invoke SendMessage, hTree, TVM_EXPAND, TVE_COLLAPSE, xsi
    .else
      invoke SendMessage, hTree, TVM_GETNEXTITEM, TVGN_CHILD, xsi
      .while xax != 0
        mov xdi, xax
        .if xdi != hGroup
          invoke SendMessage, hTree, TVM_EXPAND, TVE_COLLAPSE, xdi
        .endif
        invoke SendMessage, hTree, TVM_GETNEXTITEM, TVGN_NEXT, xdi
      .endw
    .endif
    invoke SendMessage, hTree, TVM_GETNEXTITEM, TVGN_NEXT, xsi
  .endw
  invoke SlnGroupIconsSync, xbx, hRoot                  ;Closed group icons
  ret
TouchSlnCollapse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchSlnMsg
; Purpose:    Gestures of the Solution Manager tree (SlnTreeSubclass).
; Arguments:  Arg1: -> SolutionManager.
;             Arg2..Arg5: Window procedure arguments.
; Return:     eax = TRUE if the message was handled.

TouchSlnMsg proc uses xbx xdi pSlnMgr:POINTER, hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, HTI:TVHITTESTINFO, Delta:POINT, dKind:DWORD, dItemH:DWORD

  ANNOTATION use:wParam

  mov xbx, pSlnMgr
  .if uMsg == WM_GESTURENOTIFY
    mov xax, lParam
    movsx ecx, [xax].GESTURENOTIFYSTRUCT.ptsLocation.x
    mov HTI.pt.x, ecx
    movsx ecx, [xax].GESTURENOTIFYSTRUCT.ptsLocation.y
    mov HTI.pt.y, ecx
    invoke ScreenToClient, hWnd, addr HTI.pt
    invoke SendMessage, hWnd, TVM_HITTEST, 0, addr HTI
    mov xdi, xax
    mov dKind, TGC_LIST
    .if xdi != 0
      .ifAnyBitSet HTI.flags, TVHT_ONITEM
        invoke SendMessage, hWnd, TVM_GETNEXTITEM, TVGN_CARET, 0
        .if xax == xdi
          mov dKind, TGC_NOPAN                          ;Selected item: a drag moves it
        .endif
      .endif
    .endif
    invoke TouchConfig, hWnd, dKind
    xor eax, eax                                        ;Default processing too
    ret
  .endif

  ;WM_GESTURE
  invoke TouchGestureInfo, lParam, addr GI
  .if eax == FALSE
    ret
  .endif
  mov eax, GI.dwID
  .if eax == GID_PAN
    .ifBitSet GI.dwFlags, GF_BEGIN
      invoke TouchPanBegin, addr SlnPan, addr GI
      movsx eax, GI.ptsLocation.x
      mov HTI.pt.x, eax
      movsx eax, GI.ptsLocation.y
      mov HTI.pt.y, eax
      invoke ScreenToClient, hWnd, addr HTI.pt
      invoke SendMessage, hWnd, TVM_HITTEST, 0, addr HTI
      mov SlnPan.hItem, xax
    .else
      invoke TouchPanMove, addr SlnPan, addr GI, addr Delta
      .if eax == TPA_HORZ
        ;Swipe on an item => quick menu
        invoke TouchSwipe, addr SlnPan, addr GI
        .if eax != 0 && SlnPan.hItem != 0
          invoke TouchSlnQuick, xbx, hWnd, SlnPan.hItem
        .endif
      .elseif eax != TPA_NONE
        ;Scroll by rows
        invoke SendMessage, hWnd, TVM_GETITEMHEIGHT, 0, 0
        .if SDWORD ptr eax <= 0
          mov eax, 1
        .endif
        mov dItemH, eax
        mov eax, Delta.y
        add eax, SlnPan.sdAccY
        cdq
        idiv dItemH
        mov SlnPan.sdAccY, edx
        mov Delta.y, eax
        .while SDWORD ptr Delta.y > 0
          invoke SendMessage, hWnd, WM_VSCROLL, SB_LINEUP, 0      ;Finger down => earlier rows
          dec Delta.y
        .endw
        .while SDWORD ptr Delta.y < 0
          invoke SendMessage, hWnd, WM_VSCROLL, SB_LINEDOWN, 0
          inc Delta.y
        .endw
      .endif
    .endif

  .elseif eax == GID_ZOOM
    mov eax, DWORD ptr GI.ullArguments
    .ifBitSet GI.dwFlags, GF_BEGIN
      mov SlnPan.dZoomFirst, eax
      m2m SlnPan.dZoomInit, [xbx].$Obj(SolutionManager).dZoomFactor, ecx
    .elseif SlnPan.dZoomFirst != 0
      invoke MulDiv, SlnPan.dZoomInit, eax, SlnPan.dZoomFirst
      .if eax != [xbx].$Obj(SolutionManager).dZoomFactor
        OCall xbx::SolutionManager.Zoom, eax, TRUE
      .endif
    .endif

  .elseif eax == GID_TWOFINGERTAP
    invoke TouchSlnCollapse, xbx, hWnd

  .elseif eax == GID_PRESSANDTAP
    .ifBitSet GI.dwFlags, GF_BEGIN
      invoke TouchPoints, addr GI
      invoke PostMessage, hWnd, WM_CONTEXTMENU, hWnd, xax
    .endif

  .else
    xor eax, eax                                        ;GID_BEGIN, GID_END
    ret
  .endif
  invoke CloseGestureInfoHandle, lParam
  mov eax, TRUE
  ret
TouchSlnMsg endp

; ==================================================================================================
;    Completion list
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchCcMsg
; Purpose:    Gestures of the completion list (CcListProc): pan = scroll, swipe = close.
; Arguments:  Window procedure arguments.
; Return:     eax = TRUE if the message was handled.

TouchCcMsg proc uses xbx hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, Delta:POINT, dItemH:DWORD

  ANNOTATION use:wParam

  .if uMsg == WM_GESTURENOTIFY
    invoke TouchConfig, hWnd, TGC_LIST
    xor eax, eax
    ret
  .endif
  invoke TouchGestureInfo, lParam, addr GI
  .if eax == FALSE
    ret
  .endif
  .if GI.dwID != GID_PAN
    xor eax, eax
    ret
  .endif
  .ifBitSet GI.dwFlags, GF_BEGIN
    invoke TouchPanBegin, addr CcPan, addr GI
  .else
    invoke TouchPanMove, addr CcPan, addr GI, addr Delta
    .if eax == TPA_HORZ
      invoke TouchSwipe, addr CcPan, addr GI
      .if eax != 0
        invoke CloseGestureInfoHandle, lParam
        OCall $ObjTmpl(Application).Compl::CodeComplete.Close
        mov eax, TRUE
        ret
      .endif
    .elseif eax != TPA_NONE
      invoke SendMessage, hWnd, LB_GETITEMHEIGHT, 0, 0
      .if SDWORD ptr eax <= 0
        mov eax, 1
      .endif
      mov dItemH, eax
      mov eax, Delta.y
      add eax, CcPan.sdAccY
      cdq
      idiv dItemH
      mov CcPan.sdAccY, edx
      .if eax != 0
        mov ebx, eax
        invoke SendMessage, hWnd, LB_GETTOPINDEX, 0, 0
        sub eax, ebx                                    ;Finger down => earlier items
        .if SDWORD ptr eax < 0
          xor eax, eax
        .endif
        invoke SendMessage, hWnd, LB_SETTOPINDEX, eax, 0
      .endif
    .endif
  .endif
  invoke CloseGestureInfoHandle, lParam
  mov eax, TRUE
  ret
TouchCcMsg endp

; ==================================================================================================
;    MDI client and children
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnGestureNotify
; Purpose:    Event procedure for WM_GESTURENOTIFY.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> GESTURENOTIFYSTRUCT).
; Return:     eax = Zero.

Method ClientWnd.OnGestureNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  mov xcx, [xax].GESTURENOTIFYSTRUCT.hwndTarget
  .if xcx == [xsi].hWnd
    invoke TouchConfig, [xsi].hWnd, TGC_LIST            ;Not for the children: they choose
  .endif
  invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_GESTURENOTIFY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ClientWnd.OnGesture
; Purpose:    Event procedure for WM_GESTURE (area between the MDI children):
;             two-finger swipe = next/previous window, pinch in = tile, spread = maximize,
;             press-and-tap = Window menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ClientWnd.OnGesture, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, Delta:POINT, hActive:HWND, dPrev:DWORD, dHandled:DWORD

  SetObject xsi
  mov dHandled, FALSE
  invoke TouchGestureInfo, lParam, addr GI
  .if eax != FALSE
    mov xbx, [xsi].pOwner                               ;xbx -> Application
    mov eax, GI.dwID
    .if eax == GID_PAN
      .ifBitSet GI.dwFlags, GF_BEGIN
        invoke TouchPanBegin, addr MdiPan, addr GI
      .else
        invoke TouchPanMove, addr MdiPan, addr GI, addr Delta
        .if MdiPan.dTwo != FALSE
          invoke TouchSwipe, addr MdiPan, addr GI
          .if eax != 0
            mov dPrev, 0
            .if SDWORD ptr eax > 0
              mov dPrev, 1                              ;Swipe to the right => previous
            .endif
            mov hActive, $invoke(SendMessage, [xsi].hWnd, WM_MDIGETACTIVE, 0, 0)
            .if xax != 0
              invoke SendMessage, [xsi].hWnd, WM_MDINEXT, hActive, dPrev
            .endif
          .endif
        .endif
      .endif
      mov dHandled, TRUE

    .elseif eax == GID_ZOOM
      mov eax, DWORD ptr GI.ullArguments
      .ifBitSet GI.dwFlags, GF_BEGIN
        mov MdiPan.dZoomFirst, eax
        mov MdiPan.dZoomLast, eax
      .else
        mov MdiPan.dZoomLast, eax
        .ifBitSet GI.dwFlags, GF_END
          mov eax, MdiPan.dZoomLast
          lea eax, [eax + 4*eax]                        ;5 * last
          mov ecx, MdiPan.dZoomFirst
          shl ecx, 2                                    ;4 * first
          .if eax < ecx
            ;Pinch in => tile
            invoke PostMessage, [xbx].$Obj(Application).hWnd, WM_COMMAND, IDM_WINDOW_TILE_VER, 0
          .else
            mov eax, MdiPan.dZoomLast
            shl eax, 2
            mov ecx, MdiPan.dZoomFirst
            lea ecx, [ecx + 4*ecx]
            .if eax > ecx
              ;Spread => maximize the active window
              mov hActive, $invoke(SendMessage, [xsi].hWnd, WM_MDIGETACTIVE, 0, 0)
              .if xax != 0
                invoke SendMessage, [xsi].hWnd, WM_MDIMAXIMIZE, hActive, 0
              .endif
            .endif
          .endif
        .endif
      .endif
      mov dHandled, TRUE

    .elseif eax == GID_PRESSANDTAP
      .ifBitSet GI.dwFlags, GF_BEGIN
        movsx eax, GI.ptsLocation.x
        mov Delta.x, eax
        movsx eax, GI.ptsLocation.y
        mov Delta.y, eax
        invoke TrackPopupMenuEx, [xbx].$Obj(Application).hMenuChildWnd, \
                                 TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON, \
                                 Delta.x, Delta.y, [xbx].$Obj(Application).hWnd, NULL
        invoke PostMessage, [xbx].$Obj(Application).hWnd, WM_NULL, 0, 0
      .endif
      mov dHandled, TRUE
    .endif
  .endif

  .if dHandled != FALSE
    invoke CloseGestureInfoHandle, lParam
    xor eax, eax
  .else
    invoke CallWindowProc, [xsi].pPrevWndProc, [xsi].hWnd, WM_GESTURE, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnEnterSizeMove
; Purpose:    Event procedure for WM_ENTERSIZEMOVE: remember if the move was started by touch.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Result of DefMDIChildProc.

Method ChildWnd.OnEnterSizeMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dTouchMove, $32($invoke(TouchIsTouchMsg))
  invoke DefMDIChildProc, [xsi].hWnd, WM_ENTERSIZEMOVE, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnExitSizeMove
; Purpose:    Event procedure for WM_EXITSIZEMOVE: a window moved by touch to the left or right
;             edge of the MDI client fills that half, to the bottom edge it is minimized.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     Result of DefMDIChildProc.

Method ChildWnd.OnExitSizeMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pt:POINT, Rct:RECT, hClient:HWND, dEdge:DWORD, dHalf:DWORD, dTouch:DWORD

  SetObject xsi
  m2m dTouch, [xsi].dTouchMove, eax
  mov [xsi].dTouchMove, FALSE
  .if dTouch != FALSE
    mov hClient, $invoke(GetParent, [xsi].hWnd)
    invoke GetCursorPos, addr Pt
    invoke ScreenToClient, hClient, addr Pt
    invoke GetClientRect, hClient, addr Rct
    mov dEdge, $32($invoke(AdeScale, TOUCH_EDGE))
    mov eax, Rct.right
    shr eax, 1
    mov dHalf, eax
    mov eax, Rct.right
    sub eax, dEdge
    mov ecx, Rct.bottom
    sub ecx, dEdge
    mov edx, dEdge
    .if SDWORD ptr Pt.x < SDWORD ptr edx
      invoke MoveWindow, [xsi].hWnd, 0, 0, dHalf, Rct.bottom, TRUE
    .elseif SDWORD ptr Pt.x >= SDWORD ptr eax
      mov eax, Rct.right
      sub eax, dHalf
      invoke MoveWindow, [xsi].hWnd, dHalf, 0, eax, Rct.bottom, TRUE
    .elseif SDWORD ptr Pt.y >= SDWORD ptr ecx
      invoke PostMessage, [xsi].hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0
    .endif
  .endif
  invoke DefMDIChildProc, [xsi].hWnd, WM_EXITSIZEMOVE, wParam, lParam
MethodEnd

; ==================================================================================================
;    Toolbars, statusbar, Find dialog, Setup dialog
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchBarClick
; Purpose:    NM_CLICK / NM_RCLICK of the bars (Application.OnNotify):
;             statusbar tap on the caret position or the line count => Go to line,
;             hold (right click) on a toolbar button by touch => tip with the keys,
;             right click on a toolbar or the rebar outside of a button => toolbars menu.
; Arguments:  Arg1: -> Application.
;             Arg2: -> NMMOUSE.
; Return:     eax = TRUE if handled.

TouchBarClick proc uses xbx xdi xsi pApp:POINTER, pNM:POINTER
  local cText[256]:CHR, cKeys[256]:CHR, Pt:POINT, MII:MENUITEMINFO, dCmd:DWORD, hBar:HWND

  mov xsi, pApp
  mov xbx, pNM
  mov xax, [xbx].NMHDR.hwndFrom
  mov hBar, xax

  ;Statusbar
  .if xax == [xsi].$Obj(Application).SBar.hWnd
    .if [xbx].NMHDR.code == NM_CLICK
      mov xax, [xbx].NMMOUSE.dwItemSpec
      .if xax == 1 || xax == 2                          ;Caret position, line count
        invoke PostMessage, [xsi].$Obj(Application).hWnd, WM_COMMAND, IDM_EDIT_GOTOLINE, 0
        mov eax, TRUE
        ret
      .endif
    .endif
    xor eax, eax
    ret
  .endif

  .if [xbx].NMHDR.code != NM_RCLICK
    xor eax, eax
    ret
  .endif
  mov xax, hBar
  .if xax != [xsi].$Obj(Application).TbFile.hWnd && xax != [xsi].$Obj(Application).TbEdit.hWnd && \
      xax != [xsi].$Obj(Application).TbWindow.hWnd && xax != [xsi].$Obj(Application).TbOutput.hWnd && \
      xax != [xsi].$Obj(Application).TbDebug.hWnd && xax != [xsi].$Obj(Application).TbGitHub.hWnd && \
      xax != [xsi].$Obj(Application).RBar.hWnd
    xor eax, eax
    ret
  .endif
  invoke GetCursorPos, addr Pt

  mov xax, hBar
  .if xax != [xsi].$Obj(Application).RBar.hWnd && [xbx].NMMOUSE.dwItemSpec != -1
    ;Toolbar button: tip with the keys (touch only, there is no hover)
    invoke TouchIsTouchMsg
    .if eax == FALSE
      ret
    .endif
    m2m dCmd, DWORD ptr [xbx].NMMOUSE.dwItemSpec, eax
    mov cText, 0
    invoke SendMessage, hBar, TB_GETBUTTONTEXT, dCmd, NULL
    .if SDWORD ptr eax > 0 && eax < lengthof cText
      invoke SendMessage, hBar, TB_GETBUTTONTEXT, dCmd, addr cText
    .endif
    invoke KeyListText, addr cKeys, addr KeyBinds, dKeyCount, dCmd, FALSE
    .if cKeys != 0
      .if cText != 0
        invoke StrCat, addr cText, $OfsCStr("  (")
        invoke StrCat, addr cText, addr cKeys
        invoke StrCat, addr cText, $OfsCStr(")")
      .else
        invoke StrCopy, addr cText, addr cKeys
      .endif
    .endif
    .if cText == 0
      xor eax, eax
      ret
    .endif
    invoke AdeScale, 24
    add eax, Pt.y
    invoke TouchTipShow, addr cText, Pt.x, eax
    mov eax, TRUE
    ret
  .endif

  ;Outside of a button: View > Toolbars
  mov MII.cbSize, sizeof(MENUITEMINFO)
  mov MII.fMask, MIIM_SUBMENU
  m2z MII.hSubMenu
  mov xdi, $invoke(AppMenuGet)                          ;Menu in the caption (ADE_FrameMenu.inc)
  invoke GetMenuItemInfo, xdi, IDM_VIEW_TOOLBARS, FALSE, addr MII
  .if eax != FALSE && MII.hSubMenu != 0
    invoke TrackPopupMenuEx, MII.hSubMenu, TPM_LEFTALIGN or TPM_TOPALIGN or TPM_RIGHTBUTTON, \
                             Pt.x, Pt.y, [xsi].$Obj(Application).hWnd, NULL
    invoke PostMessage, [xsi].$Obj(Application).hWnd, WM_NULL, 0, 0
  .endif
  mov eax, TRUE
  ret
TouchBarClick endp

; --------------------------------------------------------------------------------------------------
; Method:     FindDialog.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU: hold (or right click) on "Find" searches backwards
;             once (there is no <SHIFT> on a touch screen).
; Arguments:  Arg1: Window HANDLE of the control.
;             Arg2: Position.
; Return:     eax = TRUE if handled.

Method FindDialog.OnContextMenu, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dSaved:DWORD

  ANNOTATION use:lParam

  SetObject xsi
  invoke GetDlgItem, [xsi].hWnd, IDOK
  .if xax == wParam
    invoke GetDlgItem, [xsi].hWnd, IDC_RBN_UP
    invoke IsWindowEnabled, xax
    .if eax != FALSE
      mov dSaved, IDC_RBN_ALL
      invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_DOWN
      .if eax == BST_CHECKED
        mov dSaved, IDC_RBN_DOWN
      .else
        invoke IsDlgButtonChecked, [xsi].hWnd, IDC_RBN_UP
        .if eax == BST_CHECKED
          mov dSaved, IDC_RBN_UP
        .endif
      .endif
      invoke CheckRadioButton, [xsi].hWnd, IDC_RBN_DOWN, IDC_RBN_ALL, IDC_RBN_UP
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDOK, 0
      .if [xsi].hWnd != 0
        invoke CheckRadioButton, [xsi].hWnd, IDC_RBN_DOWN, IDC_RBN_ALL, dSaved
      .endif
    .endif
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.OnGestureNotify
; Purpose:    Event procedure for WM_GESTURENOTIFY: horizontal single finger pans are wanted (they
;             are not by default), so that a swipe can change the page.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> GESTURENOTIFYSTRUCT).
; Return:     eax = FALSE (default processing).

Method SetupDialog.OnGestureNotify,, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam
  mov xax, lParam
  invoke TouchConfig, [xax].GESTURENOTIFYSTRUCT.hwndTarget, TGC_LIST
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SetupDialog.OnGesture
; Purpose:    Event procedure for WM_GESTURE (also from the pages, they pass it up): a horizontal
;             swipe shows the next (to the left) or previous (to the right) page. The gesture is
;             not consumed, so that lists still scroll.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE (default processing).

Method SetupDialog.OnGesture, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, Delta:POINT

  ANNOTATION use:wParam

  SetObject xsi
  invoke TouchGestureInfo, lParam, addr GI
  .if eax != FALSE && GI.dwID == GID_PAN
    .ifBitSet GI.dwFlags, GF_BEGIN
      invoke TouchPanBegin, addr SupPan, addr GI
    .else
      invoke TouchPanMove, addr SupPan, addr GI, addr Delta
      invoke TouchSwipe, addr SupPan, addr GI
      .if eax != 0
        mov ebx, eax
        invoke SendMessage, [xsi].TabControl.hWnd, TCM_GETCURSEL, 0, 0
        sub eax, ebx                                    ;Swipe to the left => next page
        .if SDWORD ptr eax >= 0
          mov ebx, eax
          invoke SendMessage, [xsi].TabControl.hWnd, TCM_GETITEMCOUNT, 0, 0
          .if ebx < eax
            invoke SendMessage, [xsi].TabControl.hWnd, TCM_SETCURFOCUS, ebx, 0
          .endif
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; ==================================================================================================
;    Lua canvas
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchCanvasMsg
; Purpose:    Gestures of the canvas window (CvsWndProc): queued as events for the script.
;             "pan" (x, y, dx, dy), "zoom" (x, y, permille: change since the last zoom event),
;             "tap2" (x, y: two-finger tap).
; Arguments:  Window procedure arguments.
; Return:     eax = TRUE if handled.

TouchCanvasMsg proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, Delta:POINT, Pt:POINT, sdX:SDWORD, sdY:SDWORD, dDist:DWORD

  ANNOTATION use:wParam

  .if uMsg == WM_GESTURENOTIFY
    invoke TouchConfig, hWnd, TGC_FREE
    xor eax, eax
    ret
  .endif
  invoke TouchGestureInfo, lParam, addr GI
  .if eax == FALSE
    ret
  .endif
  movsx eax, GI.ptsLocation.x
  mov Pt.x, eax
  movsx eax, GI.ptsLocation.y
  mov Pt.y, eax
  invoke ScreenToClient, hWnd, addr Pt
  mov sdX, $32($invoke(CvsToLog, Pt.x))
  mov sdY, $32($invoke(CvsToLog, Pt.y))

  mov eax, GI.dwID
  .if eax == GID_PAN
    .ifBitSet GI.dwFlags, GF_BEGIN
      invoke TouchPanBegin, addr CvsPan, addr GI
      mov CvsPan.dAxis, TPA_FREE                        ;No axis lock: the script decides
    .else
      invoke TouchPanMove, addr CvsPan, addr GI, addr Delta
      mov Delta.x, $32($invoke(CvsToLog, Delta.x))
      mov Delta.y, $32($invoke(CvsToLog, Delta.y))
      .if Delta.x != 0 || Delta.y != 0
        invoke CvsPush, CVSEV_PAN, sdX, sdY, Delta.y, Delta.x, FALSE
      .endif
    .endif
  .elseif eax == GID_ZOOM
    mov eax, DWORD ptr GI.ullArguments
    mov dDist, eax
    .ifBitSet GI.dwFlags, GF_BEGIN
      mov CvsPan.dZoomLast, eax
    .elseif CvsPan.dZoomLast != 0 && eax != CvsPan.dZoomLast
      invoke MulDiv, dDist, 1000, CvsPan.dZoomLast
      m2m CvsPan.dZoomLast, dDist, ecx
      invoke CvsPush, CVSEV_ZOOM, sdX, sdY, 0, eax, FALSE
    .endif
  .elseif eax == GID_TWOFINGERTAP
    invoke CvsPush, CVSEV_TAP2, sdX, sdY, 0, 0, FALSE
  .else
    xor eax, eax
    ret
  .endif
  invoke CloseGestureInfoHandle, lParam
  mov eax, TRUE
  ret
TouchCanvasMsg endp

; ==================================================================================================
;    Print preview
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  TouchPreviewMsg
; Purpose:    Gestures of the print preview (PrnPreviewProc):
;             pinch = zoom (PREVIEWINFO.dZoom, 100 = whole page), pan = move a zoomed page or
;             swipe = next/previous page, two-finger tap = whole page, double tap = 250 % / whole.
; Arguments:  Arg1: -> PREVIEWINFO.
;             Arg2..Arg5: Window procedure arguments.
; Return:     eax = TRUE if handled.

TouchPreviewMsg proc uses xbx pInfo:POINTER, hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local GI:GESTUREINFO, Delta:POINT

  ANNOTATION use:wParam

  mov xbx, pInfo
  .if uMsg == WM_GESTURENOTIFY
    invoke TouchConfig, hWnd, TGC_FREE
    xor eax, eax
    ret
  .elseif uMsg == WM_LBUTTONDBLCLK
    .if [xbx].PREVIEWINFO.dZoom > 100
      mov [xbx].PREVIEWINFO.dZoom, 100
    .else
      mov [xbx].PREVIEWINFO.dZoom, 250
    .endif
    mov [xbx].PREVIEWINFO.Scroll.x, -1                  ;Centered
    mov [xbx].PREVIEWINFO.Scroll.y, -1
    invoke InvalidateRect, hWnd, NULL, FALSE
    mov eax, TRUE
    ret
  .endif

  invoke TouchGestureInfo, lParam, addr GI
  .if eax == FALSE
    ret
  .endif
  mov eax, GI.dwID
  .if eax == GID_PAN
    .ifBitSet GI.dwFlags, GF_BEGIN
      invoke TouchPanBegin, addr PrvPan, addr GI
      .if [xbx].PREVIEWINFO.dZoom > 100
        mov PrvPan.dAxis, TPA_FREE
      .endif
    .else
      invoke TouchPanMove, addr PrvPan, addr GI, addr Delta
      .if [xbx].PREVIEWINFO.dZoom > 100
        ;Move the page with the finger
        .if [xbx].PREVIEWINFO.Scroll.x != -1
          mov eax, Delta.x
          sub [xbx].PREVIEWINFO.Scroll.x, eax
          mov eax, Delta.y
          sub [xbx].PREVIEWINFO.Scroll.y, eax
          invoke InvalidateRect, hWnd, NULL, FALSE
        .endif
      .else
        invoke TouchSwipe, addr PrvPan, addr GI
        .if SDWORD ptr eax < 0
          invoke PrnPreviewKey, xbx, VK_NEXT
        .elseif SDWORD ptr eax > 0
          invoke PrnPreviewKey, xbx, VK_PRIOR
        .endif
      .endif
    .endif
  .elseif eax == GID_ZOOM
    mov eax, DWORD ptr GI.ullArguments
    .ifBitSet GI.dwFlags, GF_BEGIN
      mov PrvPan.dZoomFirst, eax
      mov ecx, [xbx].PREVIEWINFO.dZoom
      .if ecx <= 100
        mov ecx, 100
        mov [xbx].PREVIEWINFO.Scroll.x, -1              ;From the whole page: centered
        mov [xbx].PREVIEWINFO.Scroll.y, -1
      .endif
      mov PrvPan.dZoomInit, ecx
    .elseif PrvPan.dZoomFirst != 0
      invoke MulDiv, PrvPan.dZoomInit, eax, PrvPan.dZoomFirst
      .if SDWORD ptr eax < 100
        mov eax, 100
      .elseif eax > 800
        mov eax, 800
      .endif
      .if eax != [xbx].PREVIEWINFO.dZoom
        mov [xbx].PREVIEWINFO.dZoom, eax
        invoke InvalidateRect, hWnd, NULL, FALSE
      .endif
    .endif
  .elseif eax == GID_TWOFINGERTAP
    mov [xbx].PREVIEWINFO.dZoom, 100
    mov [xbx].PREVIEWINFO.Scroll.x, -1
    mov [xbx].PREVIEWINFO.Scroll.y, -1
    invoke InvalidateRect, hWnd, NULL, FALSE
  .else
    xor eax, eax
    ret
  .endif
  invoke CloseGestureInfoHandle, lParam
  mov eax, TRUE
  ret
TouchPreviewMsg endp
