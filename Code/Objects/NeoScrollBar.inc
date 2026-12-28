; ==================================================================================================
; Title:      NeoScrollBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoScrollBar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoScrollBarClass, "OAC_NeoScrollBar"
else
  externdef szNeoScrollBarClass:CHR                     ;Defined in the object library
endif

DEF_NEOSCROLLBAR  textequ <DEF_NEOCONTROL>

;Parts
NSB_PART_LINEUP       equ   1                           ;Arrow up or left
NSB_PART_PAGEUP       equ   2                           ;Track before the thumb
NSB_PART_THUMB        equ   3
NSB_PART_PAGEDOWN     equ   4                           ;Track behind the thumb
NSB_PART_LINEDOWN     equ   5                           ;Arrow down or right

NSB_LAYOUT struct                                       ;Positions along the scrollbar in pixels
  sdLength    SDWORD    ?                               ;Length of the scrollbar
  sdButton    SDWORD    ?                               ;Length of an arrow button
  sdTrack     SDWORD    ?                               ;Length of the track
  sdThumbPos  SDWORD    ?                               ;Start of the thumb
  sdThumbLen  SDWORD    ?                               ;Length of the thumb, 0 = no thumb
NSB_LAYOUT ends
PNSB_LAYOUT typedef ptr NSB_LAYOUT


; --------------------------------------------------------------------------------------------------
; Object:     NeoScrollBar
; Purpose:    Implement a scrollbar control.
; Notes:      - It works like the scrollbar control of Windows, so existing code can use it unchanged:
;                 - SetScrollInfo, GetScrollInfo, ... with SB_CTL (SBM_xxx messages).
;                 - The parent gets WM_VSCROLL or WM_HSCROLL (SBS_VERT) with SB_xxx codes, lParam is the
;                   window HANDLE. It has to set the new position. During SB_THUMBTRACK the position is
;                   nTrackPos (GetScrollInfo, SIF_TRACKPOS), because wParam has only 16 bits for it.
;             - With WS_TABSTOP it can get the focus: arrow keys, Page Up, Page Down, Home, End.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoScrollBar", SBS_VERT, x, y, w, h

Object NeoScrollBar, NeoScrollBarID, NeoControl
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     GetLayout,      PNSB_LAYOUT
  VirtualMethod     GetMaxPos
  VirtualMethod     GetPartColor,   DWORD
  VirtualMethod     SendScroll,     DWORD, SDWORD
  VirtualMethod     SetPos,         SDWORD

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnEnableArrows, SBM_ENABLE_ARROWS
  VirtualEvent      OnGetBarInfo,   SBM_GETSCROLLBARINFO
  VirtualEvent      OnGetPos,       SBM_GETPOS
  VirtualEvent      OnGetRange,     SBM_GETRANGE
  VirtualEvent      OnGetScrollInfo,SBM_GETSCROLLINFO
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnKeyUp,        WM_KEYUP
  VirtualEvent      OnSetPos,       SBM_SETPOS
  VirtualEvent      OnSetRange,     SBM_SETRANGE, SBM_SETRANGEREDRAW
  VirtualEvent      OnSetScrollInfo,SBM_SETSCROLLINFO
  VirtualEvent      OnTimer,        WM_TIMER

  DefineVariable    dArrowsOff,     DWORD,      0       ;ESB_DISABLE_xxx
  DefineVariable    sdMin,          SDWORD,     0
  DefineVariable    sdMax,          SDWORD,     100
  DefineVariable    dPage,          DWORD,      0
  DefineVariable    sdPos,          SDWORD,     0
  DefineVariable    sdTrackPos,     SDWORD,     0       ;Position while the thumb is dragged
  DefineVariable    sdGrab,         SDWORD,     0       ;Distance mouse - start of the thumb
  DefineVariable    MousePos,       POINT,      {}      ;Last position of the mouse, repeat timer

  RedefineVariable  pClassName,     offset szNeoScrollBarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NSB_WIDTH_MOUSE       equ   16                          ;Metrics at 96 DPI
NSB_WIDTH_TOUCH       equ   28
NSB_THUMB_MIN_MOUSE   equ   24
NSB_THUMB_MIN_TOUCH   equ   44
NSB_THUMB_GAP         equ   4                           ;Track visible beside the thumb
NSB_THUMB_GAP_HOT     equ   3

NSB_TIMER_ID          equ   1
NSB_TIMER_FIRST       equ   400                         ;[ms] First repetition
NSB_TIMER_NEXT        equ   50                          ;[ms] Next repetitions

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New value for NAX_SETVALUE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoScrollBar.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_SETVALUE
    ;Like a thumb that was dragged: the parent sets the position
    m2m [xsi].sdTrackPos, sdValue, eax
    mov [xsi].dPressedPart, NSB_PART_THUMB              ;GetScrollInfo returns sdTrackPos
    OCall xsi.SendScroll, SB_THUMBTRACK, sdValue
    mov [xsi].dPressedPart, NEO_PART_NONE
    OCall xsi.SendScroll, SB_THUMBPOSITION, sdValue
    OCall xsi.SendScroll, SB_ENDSCROLL, 0
    OCall xsi.Invalidate
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoScrollBar.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  assume xbx:ptr NEO_ACCESS_INFO
  mov [xbx].dType, UIA_ScrollBarControlTypeId
  mov [xbx].dPatterns, NAP_RANGE
  mov eax, NAF_HORIZONTAL
  .ifBitSet [xsi].dStyle, SBS_VERT
    mov eax, NAF_VERTICAL
  .endif
  or [xbx].dFlags, eax
  m2m [xbx].sdValue, [xsi].sdPos, eax
  m2m [xbx].sdMin, [xsi].sdMin, eax
  OCall xsi.GetMaxPos
  mov [xbx].sdMax, eax
  mov [xbx].dSmall, 1
  mov eax, [xsi].dPage
  .if eax == 0
    inc eax
  .endif
  mov [xbx].dLarge, eax
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.GetIdealSize
; Purpose:    Return the best thickness of the scrollbar. The length is the current length.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoScrollBar.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local Rct:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NSB_WIDTH_TOUCH
  .else
    mov eax, NSB_WIDTH_MOUSE
  .endif
  OCall xsi.Scale, eax
  mov xbx, pSize
  .ifBitSet [xsi].dStyle, SBS_VERT
    mov [xbx].POINT.x, eax
    m2m [xbx].POINT.y, Rct.bottom, eax
  .else
    mov [xbx].POINT.y, eax
    m2m [xbx].POINT.x, Rct.right, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.GetLayout
; Purpose:    Calculate the positions of the parts.
; Arguments:  Arg1: -> NSB_LAYOUT.
; Return:     Nothing.

Method NeoScrollBar.GetLayout, uses xbx xdi xsi, pLayout:PNSB_LAYOUT
  local Rct:RECT, sdMaxPos:SDWORD, sdOffset:SDWORD, sdThickness:SDWORD, dRange:DWORD, sdMinLen:SDWORD

  SetObject xsi
  mov xbx, pLayout
  assume xbx:PNSB_LAYOUT
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov eax, Rct.right
  mov ecx, Rct.bottom
  .ifBitSet [xsi].dStyle, SBS_VERT
    xchg eax, ecx
  .endif
  mov [xbx].sdLength, eax                               ;eax = length, ecx = thickness
  mov sdThickness, ecx
  shr eax, 1
  sMin eax, ecx, eax
  mov [xbx].sdButton, eax
  shl eax, 1
  neg eax
  add eax, [xbx].sdLength
  mov [xbx].sdTrack, eax
  m2z [xbx].sdThumbLen
  m2m [xbx].sdThumbPos, [xbx].sdButton, ecx

  mov sdMaxPos, $32($OCall(xsi.GetMaxPos))
  .if SDWORD ptr eax > [xsi].sdMin                      ;Otherwise there is nothing to scroll
    mov ecx, [xsi].sdMax
    sub ecx, [xsi].sdMin
    inc ecx
    mov dRange, ecx

    ;Length of the thumb
    mov xcx, [xsi].pTheme
    .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
      mov eax, NSB_THUMB_MIN_TOUCH
    .else
      mov eax, NSB_THUMB_MIN_MOUSE
    .endif
    mov sdMinLen, $32($OCall(xsi.Scale, eax))
    mov eax, sdThickness
    .if [xsi].dPage != 0
      invoke MulDiv, [xbx].sdTrack, [xsi].dPage, dRange
    .endif
    sMax eax, sdMinLen, eax
    .if SDWORD ptr eax < [xbx].sdTrack                  ;No thumb if there is no room for it
      mov [xbx].sdThumbLen, eax

      ;Position of the thumb
      mov eax, [xsi].sdPos
      .if [xsi].dPressedPart == NSB_PART_THUMB
        mov eax, [xsi].sdTrackPos
      .endif
      sub eax, [xsi].sdMin
      mov sdOffset, eax
      mov ecx, [xbx].sdTrack
      sub ecx, [xbx].sdThumbLen
      mov eax, sdMaxPos
      sub eax, [xsi].sdMin
      mov edx, ecx
      invoke MulDiv, sdOffset, edx, eax
      add [xbx].sdThumbPos, eax
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.GetMaxPos
; Purpose:    Return the highest position: the last page is completely filled.
; Arguments:  None.
; Return:     eax = Position.

Method NeoScrollBar.GetMaxPos
  SetObject xcx
  mov eax, [xcx].sdMax
  mov edx, [xcx].dPage
  .if edx != 0
    dec edx
    sub eax, edx
  .endif
  sMax eax, [xcx].sdMin, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnEnableArrows
; Purpose:    Event procedure for SBM_ENABLE_ARROWS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the state has changed. It comes from EnableScrollBar.


Method NeoScrollBar.OnEnableArrows, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  and ebx, ESB_DISABLE_BOTH
  xor eax, eax
  .if ebx != [xsi].dArrowsOff
    mov [xsi].dArrowsOff, ebx
    ;Without both arrows the scrollbar is disabled, like in Windows
    xor ecx, ecx
    .if ebx != ESB_DISABLE_BOTH
      inc ecx
    .endif
    mov ebx, ecx
    invoke EnableWindow, [xsi].hWnd, ebx
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnGetBarInfo
; Purpose:    Event procedure for SBM_GETSCROLLBARINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoScrollBar.OnGetBarInfo, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Layout:NSB_LAYOUT

  SetObject xsi
  mov xbx, lParam
  .if xbx == NULL || [xbx].SCROLLBARINFO.cbSize != sizeof(SCROLLBARINFO)
    xor eax, eax
    ExitMethod
  .endif
  invoke MemZero, xbx, sizeof(SCROLLBARINFO)
  mov [xbx].SCROLLBARINFO.cbSize, sizeof(SCROLLBARINFO)
  invoke GetWindowRect, [xsi].hWnd, addr [xbx].SCROLLBARINFO.rcScrollBar
  OCall xsi.GetLayout, addr Layout
  m2m [xbx].SCROLLBARINFO.dxyLineButton, Layout.sdButton, eax
  mov eax, Layout.sdThumbPos
  mov [xbx].SCROLLBARINFO.xyThumbTop, eax
  add eax, Layout.sdThumbLen
  mov [xbx].SCROLLBARINFO.xyThumbBottom, eax
  .if Layout.sdThumbLen == 0
    mov [xbx].SCROLLBARINFO.rgstate[0], STATE_SYSTEM_UNAVAILABLE
  .endif
  ;0 = scrollbar, 1 to 5 = arrow, page, thumb, page, arrow, like the parts here
  mov eax, [xsi].dPressedPart
  .if eax != 0 && eax <= NSB_PART_LINEDOWN
    mov [xbx].SCROLLBARINFO.rgstate[4*xax], STATE_SYSTEM_PRESSED
  .endif
  .if [xsi].dArrowsOff & ESB_DISABLE_LTUP
    mov [xbx].SCROLLBARINFO.rgstate[4*NSB_PART_LINEUP], STATE_SYSTEM_UNAVAILABLE
  .endif
  .if [xsi].dArrowsOff & ESB_DISABLE_RTDN
    mov [xbx].SCROLLBARINFO.rgstate[4*NSB_PART_LINEDOWN], STATE_SYSTEM_UNAVAILABLE
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_WANTARROWS.

Method NeoScrollBar.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnGetPos
; Purpose:    Event procedure for SBM_GETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Position.

Method NeoScrollBar.OnGetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnGetRange
; Purpose:    Event procedure for SBM_GETRANGE message.
; Arguments:  Arg1: First message parameter, -> minimum.
;             Arg2: Second message parameter, -> maximum.
; Return:     eax = Zero.

Method NeoScrollBar.OnGetRange,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, wParam
  .if xdx != NULL
    m2m DWORD ptr [xdx], [xcx].sdMin, eax
  .endif
  mov xdx, lParam
  .if xdx != NULL
    m2m DWORD ptr [xdx], [xcx].sdMax, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnGetScrollInfo
; Purpose:    Event procedure for SBM_GETSCROLLINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> SCROLLINFO.
; Return:     eax = TRUE.

Method NeoScrollBar.OnGetScrollInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr SCROLLINFO
  .ifBitSet [xbx].fMask, SIF_RANGE
    m2m [xbx].nMin, [xsi].sdMin, eax
    m2m [xbx].nMax, [xsi].sdMax, eax
  .endif
  .ifBitSet [xbx].fMask, SIF_PAGE
    m2m [xbx].nPage, [xsi].dPage, eax
  .endif
  .ifBitSet [xbx].fMask, SIF_POS
    m2m [xbx].nPos, [xsi].sdPos, eax
  .endif
  .ifBitSet [xbx].fMask, SIF_TRACKPOS
    mov eax, [xsi].sdPos
    .if [xsi].dPressedPart == NSB_PART_THUMB
      mov eax, [xsi].sdTrackPos
    .endif
    mov [xbx].nTrackPos, eax
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollBar.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPressedPart == NEO_PART_NONE && !([xsi].dCtlState & NEOS_DISABLED)
    mov ebx, -1
    mov eax, DWORD ptr wParam
    .if eax == VK_UP || eax == VK_LEFT
      mov ebx, SB_LINEUP
    .elseif eax == VK_DOWN || eax == VK_RIGHT
      mov ebx, SB_LINEDOWN
    .elseif eax == VK_PRIOR
      mov ebx, SB_PAGEUP
    .elseif eax == VK_NEXT
      mov ebx, SB_PAGEDOWN
    .elseif eax == VK_HOME
      mov ebx, SB_TOP
    .elseif eax == VK_END
      mov ebx, SB_BOTTOM
    .endif
    .if ebx != -1
      BitSet [xsi].dCtlState, NEOS_KEYPRESSED
      OCall xsi.SendScroll, ebx, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnKeyUp
; Purpose:    Event procedure for WM_KEYUP message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollBar.OnKeyUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitSet [xsi].dCtlState, NEOS_KEYPRESSED
    BitClr [xsi].dCtlState, NEOS_KEYPRESSED
    OCall xsi.SendScroll, SB_ENDSCROLL, 0
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnSetPos
; Purpose:    Event procedure for SBM_SETPOS message.
; Arguments:  Arg1: First message parameter, position.
;             Arg2: Second message parameter, redraw flag.
; Return:     eax = Previous position.

Method NeoScrollBar.OnSetPos, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdPos
  OCall xsi.SetPos, SDWORD ptr wParam
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnSetRange
; Purpose:    Event procedure for SBM_SETRANGE and SBM_SETRANGEREDRAW messages.
; Arguments:  Arg1: First message parameter, minimum.
;             Arg2: Second message parameter, maximum.
; Return:     eax = Previous position.

Method NeoScrollBar.OnSetRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdPos
  mov eax, SDWORD ptr wParam
  mov ecx, SDWORD ptr lParam
  sMax ecx, eax, ecx
  mov [xsi].sdMin, eax
  mov [xsi].sdMax, ecx
  OCall xsi.SetPos, [xsi].sdPos
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnSetScrollInfo
; Purpose:    Event procedure for SBM_SETSCROLLINFO message.
; Arguments:  Arg1: First message parameter, redraw flag.
;             Arg2: Second message parameter, -> SCROLLINFO.
; Return:     eax = Position.

Method NeoScrollBar.OnSetScrollInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr SCROLLINFO
  .ifBitSet [xbx].fMask, SIF_RANGE
    mov eax, [xbx].nMin
    mov ecx, [xbx].nMax
    sMax ecx, eax, ecx
    mov [xsi].sdMin, eax
    mov [xsi].sdMax, ecx
  .endif
  .ifBitSet [xbx].fMask, SIF_PAGE
    m2m [xsi].dPage, [xbx].nPage, eax
  .endif
  mov eax, [xsi].sdPos
  .ifBitSet [xbx].fMask, SIF_POS
    mov eax, [xbx].nPos
  .endif
  assume xbx:NOTHING
  OCall xsi.SetPos, eax                                 ;Limits the position to the new range
  mov eax, [xsi].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.OnTimer
; Purpose:    Event procedure for WM_TIMER message. Repeat the scrolling while a part is pressed.
; Arguments:  Arg1: First message parameter, timer ID.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollBar.OnTimer, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NSB_TIMER_ID
    mov ebx, [xsi].dPressedPart
    .if ebx == NEO_PART_NONE || ebx == NSB_PART_THUMB
      invoke KillTimer, [xsi].hWnd, NSB_TIMER_ID
    .else
      invoke SetTimer, [xsi].hWnd, NSB_TIMER_ID, NSB_TIMER_NEXT, NULL
      ;The thumb moves: paging stops as soon as it is below the mouse
      OCall xsi.PartAt, [xsi].MousePos.x, [xsi].MousePos.y
      .if eax != [xsi].dHotPart
        mov [xsi].dHotPart, eax
        OCall xsi.Invalidate
      .endif
      .if ebx == NSB_PART_LINEUP && ([xsi].dArrowsOff & ESB_DISABLE_LTUP)
        xor ebx, ebx
      .elseif ebx == NSB_PART_LINEDOWN && ([xsi].dArrowsOff & ESB_DISABLE_RTDN)
        xor ebx, ebx
      .endif
      .if ebx != 0 && ebx == [xsi].dHotPart
        lea eax, [ebx - 1]                              ;Part => SB_xxx
        .if ebx == NSB_PART_PAGEUP
          mov eax, SB_PAGEUP
        .elseif ebx == NSB_PART_PAGEDOWN
          mov eax, SB_PAGEDOWN
        .elseif ebx == NSB_PART_LINEDOWN
          mov eax, SB_LINEDOWN
        .endif
        OCall xsi.SendScroll, eax, 0
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.Paint
; Purpose:    Paint the scrollbar.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoScrollBar.Paint, uses xbx xdi xsi, pRect:PRECT
  local Layout:NSB_LAYOUT, Rct:RECT, dVert:DWORD, sdGap:SDWORD, sdThickness:SDWORD, dPart:DWORD
  local dClrArrow:DWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xsi].dStyle
  and eax, SBS_VERT
  mov dVert, eax
  mov eax, [xbx].RECT.right
  .if dVert == 0
    mov eax, [xbx].RECT.bottom
  .endif
  mov sdThickness, eax
  OCall xsi.GetLayout, addr Layout

  OCall xsi.GetColor, NTC_TRACK
  OCall xsi.FillBox, xbx, 0, eax

  ;Focus: frame around the scrollbar
  mov eax, [xsi].dCtlState
  and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
  .if eax == NEOS_FOCUSED
    OCall xsi.GetFocusColor
    OCall xsi.FillBox, xbx, 0, eax
    CloneRect Rct, RECT ptr [xbx], xax
    OCall xsi.Scale, -1
    GrowRect Rct, eax
    OCall xsi.GetColor, NTC_TRACK
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif

  ;Arrows
  mov dPart, NSB_PART_LINEUP
  .repeat
    m2z Rct.left
    m2z Rct.top
    m2m Rct.right, sdThickness, eax
    m2m Rct.bottom, Layout.sdButton, eax
    .if dPart == NSB_PART_LINEDOWN
      mov eax, Layout.sdLength
      mov Rct.bottom, eax
      sub eax, Layout.sdButton
      mov Rct.top, eax
    .endif
    mov edi, NEO_ARROW_UP
    .if dVert == 0
      mov eax, Rct.top                                  ;Swap x and y
      mov ecx, Rct.bottom
      m2m Rct.bottom, Rct.right, edx
      mov Rct.right, ecx
      mov Rct.left, eax
      m2z Rct.top
      mov edi, NEO_ARROW_LEFT
    .endif
    .if dPart == NSB_PART_LINEDOWN
      inc edi                                           ;Down or right
    .endif
    mov dClrArrow, $32($OCall(xsi.GetPartColor, dPart))
    .if Layout.sdThumbLen == 0
      mov dClrArrow, NTC_TEXT_DISABLED
    .endif
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      OCall xsi.GetColor, NTC_BUTTON
      OCall xsi.FillBox, addr Rct, 0, eax
      mov ebx, NEO_EDGE_RAISED
      mov eax, dPart
      .if eax == [xsi].dPressedPart
        mov ebx, NEO_EDGE_SUNKEN
      .endif
      OCall xsi.PaintEdge, addr Rct, ebx
    .endif
    OCall xsi.GetColor, dClrArrow
    OCall xsi.DrawArrow, addr Rct, edi, eax
    add dPart, NSB_PART_LINEDOWN - NSB_PART_LINEUP
  .until dPart > NSB_PART_LINEDOWN

  ;Thumb
  .if Layout.sdThumbLen != 0 && !([xsi].dCtlState & NEOS_DISABLED)
    mov eax, NSB_THUMB_GAP
    .if [xsi].dHotPart == NSB_PART_THUMB || [xsi].dPressedPart == NSB_PART_THUMB
      mov eax, NSB_THUMB_GAP_HOT
    .endif
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      xor eax, eax
    .endif
    mov sdGap, $32($OCall(xsi.Scale, eax))
    mov ecx, sdThickness
    sub ecx, eax                                        ;eax = near side, ecx = far side
    mov edx, Layout.sdThumbPos
    .if dVert != 0
      mov Rct.left, eax
      mov Rct.right, ecx
      mov Rct.top, edx
      add edx, Layout.sdThumbLen
      mov Rct.bottom, edx
    .else
      mov Rct.top, eax
      mov Rct.bottom, ecx
      mov Rct.left, edx
      add edx, Layout.sdThumbLen
      mov Rct.right, edx
    .endif
    OCall xsi.GetPartColor, NSB_PART_THUMB
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      mov eax, NTC_BUTTON
    .endif
    OCall xsi.GetColor, eax
    mov ebx, sdThickness
    sub ebx, sdGap
    sub ebx, sdGap
    shr ebx, 1                                          ;Round ends
    OCall xsi.FillBox, addr Rct, ebx, eax
    OCall xsi.PaintEdge, addr Rct, NEO_EDGE_RAISED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.GetPartColor
; Purpose:    Return the color of a part in its current state.
; Arguments:  Arg1: Part.
; Return:     eax = NTC_xxx.

Method NeoScrollBar.GetPartColor,, dPart:DWORD
  SetObject xcx
  ?mov edx, dPart
  .if ([xcx].dCtlState & NEOS_DISABLED) || \
      (edx == NSB_PART_LINEUP && ([xcx].dArrowsOff & ESB_DISABLE_LTUP)) || \
      (edx == NSB_PART_LINEDOWN && ([xcx].dArrowsOff & ESB_DISABLE_RTDN))
    mov eax, NTC_TEXT_DISABLED
  .elseif edx == [xcx].dPressedPart
    mov eax, NTC_THUMB_PRESSED
  .elseif edx == [xcx].dHotPart && [xcx].dPressedPart == NEO_PART_NONE
    mov eax, NTC_THUMB_HOT
  .else
    mov eax, NTC_THUMB
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.PartAt
; Purpose:    Return the part of the scrollbar at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NSB_PART_xxx or NEO_PART_NONE.

Method NeoScrollBar.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Layout:NSB_LAYOUT

  SetObject xsi
  ACall xsi.PartAt, sdX, sdY
  .if eax != NEO_PART_NONE
    OCall xsi.GetLayout, addr Layout
    .if Layout.sdThumbLen == 0
      xor eax, eax                                      ;Nothing to scroll
    .else
      mov ecx, sdX
      .ifBitSet [xsi].dStyle, SBS_VERT
        mov ecx, sdY
      .endif
      mov edx, Layout.sdThumbPos
      .if SDWORD ptr ecx < Layout.sdButton
        mov eax, NSB_PART_LINEUP
      .elseif SDWORD ptr ecx < edx
        mov eax, NSB_PART_PAGEUP
      .else
        add edx, Layout.sdThumbLen
        mov eax, Layout.sdLength
        sub eax, Layout.sdButton
        .if SDWORD ptr ecx < edx
          mov eax, NSB_PART_THUMB
        .elseif SDWORD ptr ecx < eax
          mov eax, NSB_PART_PAGEDOWN
        .else
          mov eax, NSB_PART_LINEDOWN
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.PartCancel
; Purpose:    The capture was lost while a part was pressed. The thumb goes back.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollBar.PartCancel, uses xsi
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NSB_TIMER_ID
  OCall xsi.SendScroll, SB_ENDSCROLL, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.PartDrag
; Purpose:    The mouse moves while a part is pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoScrollBar.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Layout:NSB_LAYOUT, sdMaxPos:SDWORD

  SetObject xsi
  m2m [xsi].MousePos.x, sdX, eax
  m2m [xsi].MousePos.y, sdY, eax
  .if [xsi].dPressedPart == NSB_PART_THUMB
    OCall xsi.GetLayout, addr Layout
    mov ebx, Layout.sdTrack
    sub ebx, Layout.sdThumbLen                          ;ebx = way of the thumb in pixels
    .if Layout.sdThumbLen != 0 && SDWORD ptr ebx > 0
      mov sdMaxPos, $32($OCall(xsi.GetMaxPos))
      mov ecx, sdX
      .ifBitSet [xsi].dStyle, SBS_VERT
        mov ecx, sdY
      .endif
      sub ecx, [xsi].sdGrab
      sub ecx, Layout.sdButton
      sMax ecx, 0, ecx
      sMin ecx, ebx, ecx
      mov eax, sdMaxPos
      sub eax, [xsi].sdMin
      invoke MulDiv, ecx, eax, ebx
      add eax, [xsi].sdMin
      .if eax != [xsi].sdTrackPos
        mov [xsi].sdTrackPos, eax
        OCall xsi.Invalidate
        OCall xsi.SendScroll, SB_THUMBTRACK, [xsi].sdTrackPos
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.PartPress
; Purpose:    A part was pressed: scroll and start the repeat timer, or start to drag the thumb.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoScrollBar.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Layout:NSB_LAYOUT

  SetObject xsi
  m2m [xsi].MousePos.x, sdX, eax
  m2m [xsi].MousePos.y, sdY, eax
  .if dPart == NSB_PART_THUMB
    m2m [xsi].sdTrackPos, [xsi].sdPos, eax
    OCall xsi.GetLayout, addr Layout
    mov eax, sdX
    .ifBitSet [xsi].dStyle, SBS_VERT
      mov eax, sdY
    .endif
    sub eax, Layout.sdThumbPos
    mov [xsi].sdGrab, eax
  .else
    OCall xsi.OnTimer, NSB_TIMER_ID, 0                  ;First step now
    .if [xsi].dPressedPart != NEO_PART_NONE             ;The parent can take the mouse
      invoke SetTimer, [xsi].hWnd, NSB_TIMER_ID, NSB_TIMER_FIRST, NULL
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.PartRelease
; Purpose:    A pressed part was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method NeoScrollBar.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NSB_TIMER_ID
  .if dPart == NSB_PART_THUMB
    OCall xsi.SendScroll, SB_THUMBPOSITION, [xsi].sdTrackPos
  .endif
  OCall xsi.SendScroll, SB_ENDSCROLL, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.SendScroll
; Purpose:    Send a WM_VSCROLL or WM_HSCROLL notification to the parent.
; Arguments:  Arg1: SB_xxx.
;             Arg2: Position for SB_THUMBTRACK and SB_THUMBPOSITION.
; Return:     Nothing.

Method NeoScrollBar.SendScroll, uses xbx xdi, dCode:DWORD, sdPos:SDWORD
  SetObject xcx
  mov xbx, [xcx].hWnd
  mov edi, WM_HSCROLL
  .ifBitSet [xcx].dStyle, SBS_VERT
    mov edi, WM_VSCROLL
  .endif
  invoke GetParent, xbx
  mov xcx, xax
  mov eax, sdPos
  shl eax, 16
  or eax, dCode
  invoke SendMessage, xcx, edi, xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.SetPos
; Purpose:    Set the position, limited to the range.
; Arguments:  Arg1: Position.
; Return:     Nothing.

Method NeoScrollBar.SetPos, uses xsi, sdNewPos:SDWORD
  SetObject xsi
  OCall xsi.GetMaxPos
  mov ecx, sdNewPos
  sMin ecx, eax, ecx
  sMax ecx, [xsi].sdMin, ecx
  .if ecx != [xsi].sdPos
    mov [xsi].sdPos, ecx
    OCall xsi.NotifyAccess
  .endif
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollBar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoScrollBarClass, $MethodAddr(NeoScrollBar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollBar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoScrollBar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoScrollBarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
