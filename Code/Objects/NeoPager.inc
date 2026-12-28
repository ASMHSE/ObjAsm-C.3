; ==================================================================================================
; Title:      NeoPager.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoPager objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoPagerClass, "OAC_NeoPager"
else
  externdef szNeoPagerClass:CHR                             ;Defined in the object library
endif

DEF_NEOPAGER          textequ <DEF_NEOCONTROL>

ifndef NEO_CLR_DEFAULT
NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
endif

; --------------------------------------------------------------------------------------------------
; Object:     NeoPager
; Purpose:    Implement a window that shows a part of a long child window, with two buttons to move it.
; Notes:      - Messages, notifications and styles like the pager of Windows, SysPager: PGM_xxx, PGN_xxx,
;               PGS_HORZ, PGS_AUTOSCROLL.
;             - The parent answers PGN_CALCSIZE with the length of the child.
;             - The mouse wheel moves the child too.
;             - Not supported: PGM_FORWARDMOUSE, PGS_DRAGNDROP, PGM_SETSCROLLINFO.
;             - WM_COMMAND and WM_NOTIFY of the child are given to the parent.

Object NeoPager, NeoPagerID, NeoBar
  RedefineMethod    Align
  VirtualMethod     GetView,          PRECT
  VirtualMethod     GetButtonBox,     DWORD, PRECT
  VirtualMethod     AskSize
  RedefineMethod    Arrange
  VirtualMethod     SetPos,           SDWORD
  VirtualMethod     Scroll,           DWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    PartCancel
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    Paint,            PRECT
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnSize,           WPARAM, LPARAM
  RedefineMethod    OnMouseMove,      WPARAM, LPARAM
  RedefineMethod    OnMouseLeave,     WPARAM, LPARAM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnSetChild,     PGM_SETCHILD
  VirtualEvent      OnRecalc,       PGM_RECALCSIZE
  VirtualEvent      OnSetPos,       PGM_SETPOS
  VirtualEvent      OnGetPos,       PGM_GETPOS
  VirtualEvent      OnSetBorder,    PGM_SETBORDER
  VirtualEvent      OnGetBorder,    PGM_GETBORDER
  VirtualEvent      OnSetBtnSize,   PGM_SETBUTTONSIZE
  VirtualEvent      OnGetBtnSize,   PGM_GETBUTTONSIZE
  VirtualEvent      OnGetBtnState,  PGM_GETBUTTONSTATE
  VirtualEvent      OnSetBkColor,   PGM_SETBKCOLOR
  VirtualEvent      OnGetBkColor,   PGM_GETBKCOLOR

  DefineVariable    hChild,         HWND,       0
  DefineVariable    sdLength,       SDWORD,     0       ;Length of the child, PGN_CALCSIZE
  DefineVariable    sdPos,          SDWORD,     0       ;First visible pixel of the child
  DefineVariable    dButtons,       DWORD,      0       ;BIT00 and BIT01: visible buttons
  DefineVariable    dButtonSize,    DWORD,      0
  DefineVariable    dUserSize,      DWORD,      0       ;PGM_SETBUTTONSIZE
  DefineVariable    sdBorder,       SDWORD,     0
  DefineVariable    dClrBack,       COLORREF,   NEO_CLR_DEFAULT

  RedefineVariable  pClassName,     offset szNeoPagerClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_PAGER_BUTTON      equ   20                          ;Length of a button at 96 DPI
NEO_PAGER_TOUCH       equ   36
NEO_PAGER_TIMER       equ   1
NEO_PAGER_DELAY       equ   400                         ;[ms]

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.Align
; Purpose:    The pager has a fixed place, only its child is moved.
; Arguments:  None.
; Return:     Nothing.

Method NeoPager.Align
  SetObject xcx
  OCall xcx.Arrange
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.Arrange
; Purpose:    Place the child window.
; Arguments:  None.
; Return:     Nothing.

Method NeoPager.Arrange, uses xbx xsi
  local Rct:RECT, sdView:SDWORD, sdX:SDWORD, sdY:SDWORD, sdW:SDWORD, sdH:SDWORD, hRegion:HRGN

  SetObject xsi
  .if [xsi].hChild != 0
    ;Size of the buttons
    mov eax, [xsi].dUserSize
    .if eax == 0
      mov ebx, NEO_PAGER_BUTTON
      mov xcx, [xsi].pTheme
      .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
        mov ebx, NEO_PAGER_TOUCH
      .endif
      OCall xsi.Scale, ebx
    .endif
    mov [xsi].dButtonSize, eax

    ;Without buttons, everything can be visible. Otherwise each of them is visible as long as there is
    ;something on its side
    m2z [xsi].dButtons
    mov sdView, $32($OCall(xsi.GetView, addr Rct))
    .if eax >= [xsi].sdLength
      m2z [xsi].sdPos
    .else
      sMax [xsi].sdPos, 0, eax
      mov ecx, [xsi].sdLength                           ;At the end there is only the first button
      sub ecx, sdView
      add ecx, [xsi].dButtonSize
      sMin eax, ecx, eax
      mov [xsi].sdPos, eax
      .if eax != 0
        or [xsi].dButtons, BIT00
      .endif
      .if SDWORD ptr eax < ecx
        or [xsi].dButtons, BIT01
      .endif
      OCall xsi.GetView, addr Rct
    .endif

    ;Place, the child is larger than the view and gets a region
    m2m sdX, Rct.left, eax
    m2m sdY, Rct.top, eax
    mov eax, Rct.right
    sub eax, Rct.left
    mov sdW, eax
    mov eax, Rct.bottom
    sub eax, Rct.top
    mov sdH, eax
    mov ebx, [xsi].sdPos
    .ifBitSet [xsi].dStyle, PGS_HORZ
      mov Rct.left, ebx
      m2z Rct.top
      mov eax, ebx
      add eax, sdW
      mov Rct.right, eax
      m2m Rct.bottom, sdH, eax
      sub sdX, ebx
      sMax sdW, [xsi].sdLength, eax
      mov sdW, eax
    .else
      mov Rct.top, ebx
      m2z Rct.left
      mov eax, ebx
      add eax, sdH
      mov Rct.bottom, eax
      m2m Rct.right, sdW, eax
      sub sdY, ebx
      sMax sdH, [xsi].sdLength, eax
      mov sdH, eax
    .endif
    mov hRegion, $invoke(CreateRectRgnIndirect, addr Rct)
    invoke SetWindowRgn, [xsi].hChild, hRegion, TRUE    ;The window owns the region now
    invoke SetWindowPos, [xsi].hChild, 0, sdX, sdY, sdW, sdH, \
                         SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
  .endif
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.AskSize
; Purpose:    Ask the parent for the length of the child with PGN_CALCSIZE.
; Arguments:  None.
; Return:     Nothing.

Method NeoPager.AskSize, uses xsi
  local Info:NMPGCALCSIZE, Rct:RECT, Box:RECT

  SetObject xsi
  .if [xsi].hChild != 0
    invoke GetClientRect, [xsi].hWnd, addr Rct
    invoke GetWindowRect, [xsi].hChild, addr Box
    .ifBitSet [xsi].dStyle, PGS_HORZ
      mov Info.dwFlag, PGF_CALCWIDTH
      mov eax, Box.right
      sub eax, Box.left
      mov Info.iWidth, eax
      m2m Info.iHeight, Rct.bottom, eax
    .else
      mov Info.dwFlag, PGF_CALCHEIGHT
      m2m Info.iWidth, Rct.right, eax
      mov eax, Box.bottom
      sub eax, Box.top
      mov Info.iHeight, eax
    .endif
    OCall xsi.SendNotify, addr Info, PGN_CALCSIZE
    mov eax, Info.iHeight
    .ifBitSet [xsi].dStyle, PGS_HORZ
      mov eax, Info.iWidth
    .endif
    mov [xsi].sdLength, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoPager.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_PaneControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.GetButtonBox
; Purpose:    Return the area of a button.
; Arguments:  Arg1: PGB_TOPORLEFT or PGB_BOTTOMORRIGHT.
;             Arg2: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoPager.GetButtonBox, uses xbx xsi, dButton:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov ecx, [xsi].dButtonSize
  .ifBitSet [xsi].dStyle, PGS_HORZ
    .if dButton == PGB_TOPORLEFT
      mov [xbx].RECT.right, ecx
    .else
      mov eax, [xbx].RECT.right
      sub eax, ecx
      mov [xbx].RECT.left, eax
    .endif
  .else
    .if dButton == PGB_TOPORLEFT
      mov [xbx].RECT.bottom, ecx
    .else
      mov eax, [xbx].RECT.bottom
      sub eax, ecx
      mov [xbx].RECT.top, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.GetView
; Purpose:    Return the area for the child between the visible buttons.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     eax = Length in the direction of the movement.

Method NeoPager.GetView, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  mov ecx, [xsi].sdBorder
  mov eax, [xsi].dButtons
  .ifBitSet [xsi].dStyle, PGS_HORZ
    add [xbx].RECT.left, ecx
    sub [xbx].RECT.right, ecx
    mov ecx, [xsi].dButtonSize
    .if eax & BIT00
      add [xbx].RECT.left, ecx
    .endif
    .if eax & BIT01
      sub [xbx].RECT.right, ecx
    .endif
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
  .else
    add [xbx].RECT.top, ecx
    sub [xbx].RECT.bottom, ecx
    mov ecx, [xsi].dButtonSize
    .if eax & BIT00
      add [xbx].RECT.top, ecx
    .endif
    .if eax & BIT01
      sub [xbx].RECT.bottom, ecx
    .endif
    mov eax, [xbx].RECT.bottom
    sub eax, [xbx].RECT.top
  .endif
  sMax eax, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE      ;Tab reaches the child windows
  or eax, WS_EX_CONTROLPARENT
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE, xax
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnGetBkColor
; Purpose:    Event procedure for PGM_GETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPager.OnGetBkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrBack
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnGetBorder
; Purpose:    Event procedure for PGM_GETBORDER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPager.OnGetBorder,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdBorder
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnGetBtnSize
; Purpose:    Event procedure for PGM_GETBUTTONSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPager.OnGetBtnSize,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dButtonSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnGetBtnState
; Purpose:    Event procedure for PGM_GETBUTTONSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = PGF_xxx.

Method NeoPager.OnGetBtnState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov edx, DWORD ptr lParam
  inc edx                                               ;Part, the bits have the same values
  mov eax, PGF_INVISIBLE
  .if edx & [xcx].dButtons
    mov eax, PGF_NORMAL
    .if edx == [xcx].dHotPart
      mov eax, PGF_HOT
      .if edx == [xcx].dPressedPart
        mov eax, PGF_DEPRESSED
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnGetPos
; Purpose:    Event procedure for PGM_GETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoPager.OnGetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnMouseLeave
; Purpose:    Event procedure for WM_MOUSELEAVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dPressedPart == 0
    invoke KillTimer, [xsi].hWnd, NEO_PAGER_TIMER
  .endif
  ACall xsi.OnMouseLeave, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnMouseMove
; Purpose:    Event procedure for WM_MOUSEMOVE message. With PGS_AUTOSCROLL a button works without a click.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dHotPart
  ACall xsi.OnMouseMove, wParam, lParam
  .if ebx != [xsi].dHotPart && ([xsi].dStyle & PGS_AUTOSCROLL) && [xsi].dPressedPart == 0
    invoke KillTimer, [xsi].hWnd, NEO_PAGER_TIMER
    .if [xsi].dHotPart != 0
      invoke SetTimer, [xsi].hWnd, NEO_PAGER_TIMER, NEO_PAGER_DELAY, NULL
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnMouseWheel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movsx eax, wParam.DOUBLEWORD.HiWrd
  mov ecx, PGB_TOPORLEFT
  .if SDWORD ptr eax < 0
    mov ecx, PGB_BOTTOMORRIGHT
  .endif
  mov eax, ecx
  OCall xsi.Scroll, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnRecalc
; Purpose:    Event procedure for PGM_RECALCSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnRecalc, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.AskSize
  OCall xsi.Arrange
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnSetBkColor
; Purpose:    Event procedure for PGM_SETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoPager.OnSetBkColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrBack
  m2m [xsi].dClrBack, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnSetBorder
; Purpose:    Event procedure for PGM_SETBORDER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous border.

Method NeoPager.OnSetBorder, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdBorder
  m2m [xsi].sdBorder, DWORD ptr lParam, eax
  OCall xsi.Arrange
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnSetBtnSize
; Purpose:    Event procedure for PGM_SETBUTTONSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous size.

Method NeoPager.OnSetBtnSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dButtonSize
  m2m [xsi].dUserSize, DWORD ptr lParam, eax
  mov [xsi].dButtonSize, eax
  OCall xsi.Arrange
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnSetChild
; Purpose:    Event procedure for PGM_SETCHILD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnSetChild, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hChild
  .if xbx != 0
    invoke IsWindow, xbx
    .if eax != FALSE
      invoke SetWindowRgn, xbx, 0, FALSE
      invoke ShowWindow, xbx, SW_HIDE
    .endif
  .endif
  m2m [xsi].hChild, lParam, xax
  m2z [xsi].sdPos
  m2z [xsi].dButtons
  .if xax != 0
    invoke SetParent, xax, [xsi].hWnd
  .endif
  OCall xsi.AskSize
  OCall xsi.Arrange
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnSetPos
; Purpose:    Event procedure for PGM_SETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnSetPos,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetPos, SDWORD ptr lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnSize
; Purpose:    Event procedure for WM_SIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnSize, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.AskSize
  OCall xsi.Arrange
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The button is still pressed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPager.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dHotPart
  .if eax != 0
    .if [xsi].dPressedPart != 0 || ([xsi].dStyle & PGS_AUTOSCROLL)
      dec eax
      OCall xsi.Scroll, eax
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.Paint
; Purpose:    Paint the buttons.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoPager.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dFace:DWORD, dClr:DWORD, dArrow:DWORD

  SetObject xsi
  .if [xsi].dClrBack != NEO_CLR_DEFAULT
    OCall xsi.FillBox, pRect, 0, [xsi].dClrBack
  .endif
  xor ebx, ebx
  .while ebx < 2
    lea edi, [ebx + 1]
    .if edi & [xsi].dButtons
      OCall xsi.GetButtonBox, ebx, addr Rct
      mov dFace, -1
      mov dClr, NTC_TEXT
      .if edi == [xsi].dHotPart
        mov dFace, NTC_FACE_HOT
        mov dClr, NTC_TEXT_HOT
        .if edi == [xsi].dPressedPart
          mov dFace, NTC_FACE_PRESSED
          mov dClr, NTC_TEXT_PRESSED
        .endif
      .endif
      .if dFace != -1
        mov dFace, $32($OCall(xsi.GetColor, dFace))
        mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
        OCall xsi.FillBox, addr Rct, edi, dFace
      .endif
      mov eax, NEO_ARROW_UP
      .if ebx != 0
        mov eax, NEO_ARROW_DOWN
      .endif
      .ifBitSet [xsi].dStyle, PGS_HORZ
        mov eax, NEO_ARROW_LEFT
        .if ebx != 0
          mov eax, NEO_ARROW_RIGHT
        .endif
      .endif
      mov dArrow, eax
      mov dClr, $32($OCall(xsi.GetColor, dClr))
      OCall xsi.DrawArrow, addr Rct, dArrow, dClr
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = 1 = first button, 2 = second button or NEO_PART_NONE.

Method NeoPager.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  .while ebx < 2
    lea ecx, [ebx + 1]
    .if ecx & [xsi].dButtons
      OCall xsi.GetButtonBox, ebx, addr Rct
      mov eax, sdX
      mov ecx, sdY
      .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
          SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom
        lea eax, [ebx + 1]
        ExitMethod
      .endif
    .endif
    inc ebx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.PartCancel
; Purpose:    The mouse capture was lost.
; Arguments:  None.
; Return:     Nothing.

Method NeoPager.PartCancel, uses xsi
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NEO_PAGER_TIMER
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.PartPress
; Purpose:    The mouse button was pressed on a button.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoPager.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov ebx, dPart
  dec ebx
  invoke SetTimer, [xsi].hWnd, NEO_PAGER_TIMER, NEO_PAGER_DELAY, NULL
  OCall xsi.Scroll, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.PartRelease
; Purpose:    The mouse button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method NeoPager.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, NEO_PAGER_TIMER
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.Scroll
; Purpose:    Move the child by one page.
; Arguments:  Arg1: PGB_TOPORLEFT or PGB_BOTTOMORRIGHT.
; Return:     Nothing.

Method NeoPager.Scroll, uses xbx xsi, dButton:DWORD
  local Info:NMPGSCROLL, Rct:RECT

  SetObject xsi
  mov eax, dButton
  mov ecx, BIT00
  .if eax != PGB_TOPORLEFT
    mov ecx, BIT01
  .endif
  .if ecx & [xsi].dButtons
    invoke MemZero, addr Info, sizeof(NMPGSCROLL)
    mov ebx, $32($OCall(xsi.GetView, addr Rct))
    CloneRect Info.rcParent, Rct, xax
    mov Info.iScroll, ebx
    .ifBitSet [xsi].dStyle, PGS_HORZ
      m2m Info.iXpos, [xsi].sdPos, eax
      mov eax, PGF_SCROLLLEFT
      .if dButton != PGB_TOPORLEFT
        mov eax, PGF_SCROLLRIGHT
      .endif
    .else
      m2m Info.iYpos, [xsi].sdPos, eax
      mov eax, PGF_SCROLLUP
      .if dButton != PGB_TOPORLEFT
        mov eax, PGF_SCROLLDOWN
      .endif
    .endif
    mov Info.iDir, eax
    xor ebx, ebx
    invoke GetKeyState, VK_SHIFT
    .if ax & 8000h
      or ebx, PGK_SHIFT
    .endif
    invoke GetKeyState, VK_CONTROL
    .if ax & 8000h
      or ebx, PGK_CONTROL
    .endif
    invoke GetKeyState, VK_MENU
    .if ax & 8000h
      or ebx, PGK_MENU
    .endif
    mov Info.fwKeys, bx
    OCall xsi.SendNotify, addr Info, PGN_SCROLL
    mov eax, Info.iScroll
    .if dButton == PGB_TOPORLEFT
      neg eax
    .endif
    add eax, [xsi].sdPos
    OCall xsi.SetPos, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.SetPos
; Purpose:    Move the child.
; Arguments:  Arg1: First visible pixel of the child.
; Return:     Nothing.

Method NeoPager.SetPos, uses xsi, sdNewPos:SDWORD
  SetObject xsi
  m2m [xsi].sdPos, sdNewPos, eax
  OCall xsi.Arrange
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoPager.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoPagerClass, $MethodAddr(NeoPager.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPager.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoPager.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoPagerID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
