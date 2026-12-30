; ==================================================================================================
; Title:      NeoSplitter.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoSplitter objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Line and grip are exactly in the middle at every thickness and length. The bar has an
;                 odd thickness if the line has one.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSplitterClass, "OAC_NeoSplitter"
else
  externdef szNeoSplitterClass:CHR                          ;Defined in the object library
endif

DEF_NEOSPLITTER       textequ <DEF_NEOCONTROL>

;Styles
NSPS_HORZ             equ   BIT00                       ;Horizontal bar, one pane above the other
NSPS_FIXSECOND        equ   BIT01
NSPS_PROPORTIONAL     equ   BIT02
NSPS_NOCOLLAPSE       equ   BIT03

;Messages
NSPM_SETPANES         equ   WM_USER + 1                 ;wParam and lParam = window HANDLEs
;wParam and lParam = smallest sizes in pixels
NSPM_SETLIMITS        equ   WM_USER + 2
NSPM_SETAREA          equ   WM_USER + 3                 ;lParam -> RECT or NULL
NSPM_SETPOS           equ   WM_USER + 4                 ;wParam = size of the first pane
NSPM_GETPOS           equ   WM_USER + 5
NSPM_COLLAPSE         equ   WM_USER + 6                 ;wParam = 0, 1 or 2
NSPM_GETCOLLAPSED     equ   WM_USER + 7

;Notifications
NSPN_MOVED            equ   -3001

NMNEOSPLITTER struct
  Hdr         NMHDR     <>
  sdPosition  SDWORD    ?                               ;Size of the first pane
  dCollapsed  DWORD     ?                               ;0 or the hidden pane
NMNEOSPLITTER ends

; --------------------------------------------------------------------------------------------------
; Object:     NeoSplitter
; Purpose:    Implement a bar between two windows that changes their sizes.
; Notes:      - NSPM_SETPANES gives it the two windows. They have the same parent as the bar.
;             - Without NSPM_SETAREA, the area is what bar and panes occupy now. If the size of the parent
;               changes, it sends NSPM_SETAREA with the new RECT and the bar arranges both panes. NSPS_FIXSECOND
;               keeps the size of the second one, NSPS_PROPORTIONAL the ratio, otherwise the first one stays.
;             - A double click or Enter hides the smaller pane or shows it again. With WS_TABSTOP the arrow keys,
;               Home and End move the bar.
;             - WM_NOTIFY with NSPN_MOVED, NMNEOSPLITTER, tells the parent about a new position.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoSplitter", WS_TABSTOP, x, y, w, h

Object NeoSplitter, NeoSplitterID, NeoControl
  VirtualMethod     GetThickness
  RedefineMethod    GetIdealSize,     PPOINT
  VirtualMethod     GetPlace,         HWND, PRECT
  VirtualMethod     UpdateArea
  VirtualMethod     GetLength
  VirtualMethod     Place
  VirtualMethod     PlacePane,        HANDLE, HWND, PRECT, DWORD
  VirtualMethod     MoveTo,           SDWORD
  VirtualMethod     Collapse,         DWORD
  VirtualMethod     Toggle
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  RedefineMethod    Paint,            PRECT
  StaticMethod      FitSize,        SDWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnSetPanes,     NSPM_SETPANES
  VirtualEvent      OnSetLimits,    NSPM_SETLIMITS
  VirtualEvent      OnSetArea,      NSPM_SETAREA
  VirtualEvent      OnSetPos,       NSPM_SETPOS
  VirtualEvent      OnGetPos,       NSPM_GETPOS
  VirtualEvent      OnCollapse,     NSPM_COLLAPSE
  VirtualEvent      OnGetCollapsed, NSPM_GETCOLLAPSED

  DefineVariable    hPane1,         HWND,       0       ;Left or upper window
  DefineVariable    hPane2,         HWND,       0       ;Right or lower window
  ;Bar and panes, client coordinates of the parent
  DefineVariable    Area,           RECT,       {}
  DefineVariable    dAreaSet,       DWORD,      FALSE   ;NSPM_SETAREA
  ;Size of the first pane, also while one is hidden
  DefineVariable    sdPos,          SDWORD,     0
  DefineVariable    sdMin1,         SDWORD,     0
  DefineVariable    sdMin2,         SDWORD,     0
  DefineVariable    dCollapsed,     DWORD,      0       ;1 or 2 = hidden pane
  DefineVariable    sdGrab,         SDWORD,     0       ;Position of the mouse on the bar
  DefineVariable    dMoved,         DWORD,      FALSE

  RedefineVariable  pClassName,     offset szNeoSplitterClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_SPLIT_MOUSE       equ   8                           ;Thickness at 96 DPI
NEO_SPLIT_TOUCH       equ   16
NEO_SPLIT_GRIP        equ   24                          ;Length of the grip
NEO_SPLIT_STEP        equ   10                          ;Way of an arrow key

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.Collapse
; Purpose:    Hide a pane or show it again.
; Arguments:  Arg1: 0 = both are visible, 1 = hide the first one, 2 = hide the second one.
; Return:     Nothing.

Method NeoSplitter.Collapse, uses xsi, dSide:DWORD
  local Info:NMNEOSPLITTER

  SetObject xsi
  mov eax, dSide
  .if eax != [xsi].dCollapsed
    .if [xsi].dCollapsed == 0
      OCall xsi.UpdateArea                              ;It remembers the position
      mov eax, dSide
    .endif
    mov [xsi].dCollapsed, eax
    OCall xsi.Place
    OCall xsi.Invalidate
    OCall xsi.NotifyAccess
    m2m Info.sdPosition, [xsi].sdPos, eax
    m2m Info.dCollapsed, [xsi].dCollapsed, eax
    OCall xsi.SendNotify, addr Info, NSPN_MOVED         ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New position.
; Return:     eax = NAR_xxx.

Method NeoSplitter.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_SETVALUE
    OCall xsi.MoveTo, sdValue                           ;Last call, it can destroy the object
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.FitSize
; Purpose:    Return a size that can be centered exactly: size and space are both even or both odd.
; Arguments:  Arg1: Wanted size in pixels.
;             Arg2: Space in pixels.
; Return:     eax = Wanted size or 1 pixel more.

Method NeoSplitter.FitSize,, sdSize:SDWORD, sdSpace:SDWORD
  mov eax, sdSize
  mov ecx, sdSpace
  xor ecx, eax
  and ecx, 1
  add eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoSplitter.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_SeparatorControlTypeId
  mov [xbx].dPatterns, NAP_RANGE
  .if [xsi].dCollapsed == 0
    OCall xsi.UpdateArea
  .endif
  m2m [xbx].sdMin, [xsi].sdMin1, eax
  OCall xsi.GetLength
  mov ecx, eax
  sub eax, [xsi].sdMin2
  sMax eax, [xsi].sdMin1, eax
  mov [xbx].sdMax, eax
  mov eax, [xsi].sdPos
  .if [xsi].dCollapsed == 1
    m2z [xbx].sdMin
    xor eax, eax
  .elseif [xsi].dCollapsed == 2
    mov [xbx].sdMax, ecx
    mov eax, ecx
  .endif
  mov [xbx].sdValue, eax
  mov [xbx].dSmall, $32($OCall(xsi.Scale, NEO_SPLIT_STEP))
  mov [xbx].dLarge, eax
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    or [xbx].dFlags, NAF_HORIZONTAL
  .else
    or [xbx].dFlags, NAF_VERTICAL
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.GetIdealSize
; Purpose:    Return the best size of the bar, the length stays.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoSplitter.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local Rct:RECT

  SetObject xsi
  mov xbx, pSize
  invoke GetClientRect, [xsi].hWnd, addr Rct
  OCall xsi.GetThickness
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov [xbx].POINT.y, eax
    m2m [xbx].POINT.x, Rct.right, ecx
  .else
    mov [xbx].POINT.x, eax
    m2m [xbx].POINT.y, Rct.bottom, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.GetLength
; Purpose:    Return the space for both panes without the bar.
; Arguments:  None.
; Return:     eax = Pixels.

Method NeoSplitter.GetLength, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].Area.right
  sub ebx, [xsi].Area.left
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov ebx, [xsi].Area.bottom
    sub ebx, [xsi].Area.top
  .endif
  OCall xsi.GetThickness
  sub ebx, eax
  sMax ebx, 0, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.GetPlace
; Purpose:    Return the place of a window inside of the parent.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: -> RECT, client coordinates of the parent.
; Return:     Nothing.

Method NeoSplitter.GetPlace, uses xbx xdi, hWindow:HWND, pRect:PRECT
  SetObject xcx
  mov xbx, pRect
  mov xdi, $invoke(GetParent, [xcx].hWnd)
  invoke GetWindowRect, hWindow, xbx
  invoke MapWindowPoints, 0, xdi, xbx, 2
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.GetThickness
; Purpose:    Return the thickness of the bar.
; Arguments:  None.
; Return:     eax = Pixels.

Method NeoSplitter.GetThickness, uses xbx xsi
  SetObject xsi
  mov xcx, [xsi].pTheme
  mov eax, NEO_SPLIT_MOUSE
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_SPLIT_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, eax))
  OCall xsi.Scale, 1
  OCall xsi.FitSize, ebx, eax                           ;The thin line can be centered
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.MoveTo
; Purpose:    Move the bar and tell it the parent.
; Arguments:  Arg1: Wanted size of the first pane in pixels.
; Return:     Nothing.

Method NeoSplitter.MoveTo, uses xbx xsi, sdPosition:SDWORD
  local Info:NMNEOSPLITTER

  SetObject xsi
  mov ebx, [xsi].sdPos
  .if [xsi].dCollapsed != 0
    m2z [xsi].dCollapsed
    mov ebx, -1
  .endif
  m2m [xsi].sdPos, sdPosition, eax
  OCall xsi.Place
  .if ebx != [xsi].sdPos
    OCall xsi.NotifyAccess
    m2m Info.sdPosition, [xsi].sdPos, eax
    m2z Info.dCollapsed
    OCall xsi.SendNotify, addr Info, NSPN_MOVED         ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnCollapse
; Purpose:    Event procedure for NSPM_COLLAPSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSplitter.OnCollapse,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Collapse, DWORD ptr wParam                  ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnGetCollapsed
; Purpose:    Event procedure for NSPM_GETCOLLAPSED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoSplitter.OnGetCollapsed,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCollapsed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. Enter is wanted too, but not from the default button.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoSplitter.OnGetDlgCode, uses xbx, wParam:WPARAM, lParam:LPARAM
  mov ebx, DLGC_WANTARROWS
  mov xax, lParam
  .if xax != NULL
    .if [xax].MSG.message == WM_KEYDOWN && [xax].MSG.wParam == VK_RETURN
      or ebx, DLGC_WANTMESSAGE
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnGetPos
; Purpose:    Event procedure for NSPM_GETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Size of the first pane in pixels.

Method NeoSplitter.OnGetPos, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dCollapsed == 0
    OCall xsi.UpdateArea
  .endif
  mov eax, [xsi].sdPos
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSplitter.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edi, DWORD ptr wParam
  .if edi == VK_RETURN || edi == VK_SPACE
    OCall xsi.Toggle                                    ;Last call, it can destroy the object
  .else
    .if [xsi].dCollapsed == 0
      OCall xsi.UpdateArea
    .endif
    mov ebx, $32($OCall(xsi.Scale, NEO_SPLIT_STEP))
    .if edi == VK_LEFT || edi == VK_UP
      neg ebx
      add ebx, [xsi].sdPos
    .elseif edi == VK_RIGHT || edi == VK_DOWN
      add ebx, [xsi].sdPos
    .elseif edi == VK_HOME
      xor ebx, ebx
    .elseif edi == VK_END
      mov ebx, $32($OCall(xsi.GetLength))
    .else
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.MoveTo, ebx                               ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnSetArea
; Purpose:    Event procedure for NSPM_SETAREA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSplitter.OnSetArea, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if xbx == NULL
    m2z [xsi].dAreaSet
  .else
    .if [xsi].dAreaSet == FALSE && [xsi].dCollapsed == 0
      OCall xsi.UpdateArea                              ;Present position
    .endif
    mov edi, $32($OCall(xsi.GetLength))
    CloneRect [xsi].Area, RECT ptr [xbx], xax
    mov [xsi].dAreaSet, TRUE
    OCall xsi.GetLength
    .ifBitSet [xsi].dStyle, NSPS_FIXSECOND
      sub eax, edi
      add [xsi].sdPos, eax
    .elseif [xsi].dStyle & NSPS_PROPORTIONAL
      .if edi != 0
        invoke MulDiv, [xsi].sdPos, eax, edi
        mov [xsi].sdPos, eax
      .endif
    .endif
    OCall xsi.Place
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoSplitter.OnSetCursor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .ifBitSet [xcx].dStyle, NSPS_HORZ
    invoke LoadCursor, 0, IDC_SIZENS
  .else
    invoke LoadCursor, 0, IDC_SIZEWE
  .endif
  invoke SetCursor, xax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnSetLimits
; Purpose:    Event procedure for NSPM_SETLIMITS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSplitter.OnSetLimits,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].sdMin1, DWORD ptr wParam, eax
  m2m [xcx].sdMin2, DWORD ptr lParam, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnSetPanes
; Purpose:    Event procedure for NSPM_SETPANES message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSplitter.OnSetPanes,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].hPane1, wParam, xax
  m2m [xcx].hPane2, lParam, xax
  m2z [xcx].dCollapsed
  OCall xcx.UpdateArea
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.OnSetPos
; Purpose:    Event procedure for NSPM_SETPOS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSplitter.OnSetPos, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dCollapsed == 0
    OCall xsi.UpdateArea
  .endif
  OCall xsi.MoveTo, SDWORD ptr wParam                   ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.Paint
; Purpose:    Paint the line and the grip.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoSplitter.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dClr:COLORREF, sdDot:SDWORD, sdPixel:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.PaintFocus, xbx
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov sdDot, $32($OCall(xsi.Scale, 2))

  ;Thickness and length of the bar
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov ecx, [xbx].RECT.bottom
  sub ecx, [xbx].RECT.top
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    xchg eax, ecx
  .endif
  mov sdWidth, eax
  mov sdHeight, ecx

  ;Under the mouse the line is thicker and has the accent color
  mov eax, NTC_BORDER_DISABLED
  .if [xsi].dHotPart != NEO_PART_NONE || [xsi].dPressedPart != NEO_PART_NONE
    m2m sdPixel, sdDot, ecx
    mov eax, NTC_ACCENT
  .endif
  mov dClr, $32($OCall(xsi.GetColor, eax))
  mov sdPixel, $32($OCall(xsi.FitSize, sdPixel, sdWidth))
  CloneRect Rct, RECT ptr [xbx], xax
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov eax, Rct.top
    add eax, Rct.bottom
    sub eax, sdPixel
    sar eax, 1
    mov Rct.top, eax
    add eax, sdPixel
    mov Rct.bottom, eax
  .else
    mov eax, Rct.left
    add eax, Rct.right
    sub eax, sdPixel
    sar eax, 1
    mov Rct.left, eax
    add eax, sdPixel
    mov Rct.right, eax
  .endif
  OCall xsi.FillBox, addr Rct, 0, dClr

  ;Grip: a short thick piece in the middle
  mov eax, NTC_BORDER
  .if [xsi].dHotPart != NEO_PART_NONE || [xsi].dPressedPart != NEO_PART_NONE
    mov eax, NTC_ACCENT
  .endif
  mov dClr, $32($OCall(xsi.GetColor, eax))
  mov eax, sdDot
  add eax, eax
  mov sdPixel, $32($OCall(xsi.FitSize, eax, sdWidth))
  OCall xsi.Scale, NEO_SPLIT_GRIP
  mov edi, $32($OCall(xsi.FitSize, eax, sdHeight))
  mov eax, [xbx].RECT.left
  add eax, [xbx].RECT.right
  mov ecx, [xbx].RECT.top
  add ecx, [xbx].RECT.bottom
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    sub eax, edi
    sar eax, 1
    mov Rct.left, eax
    add eax, edi
    mov Rct.right, eax
    sub ecx, sdPixel
    sar ecx, 1
    mov Rct.top, ecx
    add ecx, sdPixel
    mov Rct.bottom, ecx
  .else
    sub eax, sdPixel
    sar eax, 1
    mov Rct.left, eax
    add eax, sdPixel
    mov Rct.right, eax
    sub ecx, edi
    sar ecx, 1
    mov Rct.top, ecx
    add ecx, edi
    mov Rct.bottom, ecx
  .endif
  OCall xsi.FillBox, addr Rct, sdDot, dClr
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.PartDrag
; Purpose:    The mouse was moved with the pressed button.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoSplitter.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov ebx, sdX
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov ebx, sdY
  .endif
  ;The bar moves with the mouse, so this is the way
  sub ebx, [xsi].sdGrab
  .if ebx != 0
    .if [xsi].dCollapsed == 1
      m2z [xsi].sdPos
    .elseif [xsi].dCollapsed == 2
      OCall xsi.GetLength
      mov [xsi].sdPos, eax
    .endif
    mov [xsi].dMoved, TRUE
    add ebx, [xsi].sdPos
    OCall xsi.MoveTo, ebx                               ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.PartPress
; Purpose:    The mouse button was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoSplitter.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dCollapsed == 0
    OCall xsi.UpdateArea
  .endif
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  .if eax & WS_TABSTOP
    invoke SetFocus, [xsi].hWnd
  .endif
  mov eax, sdX
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov eax, sdY
  .endif
  mov [xsi].sdGrab, eax
  m2z [xsi].dMoved
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.PartRelease
; Purpose:    The mouse button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method NeoSplitter.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if [xsi].dMoved == FALSE
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      OCall xsi.Toggle                                  ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.Place
; Purpose:    Move bar and panes to their places.
; Arguments:  None.
; Return:     Nothing.

Method NeoSplitter.Place, uses xbx xdi xsi
  local Bar:RECT, Rct:RECT, sdBar:SDWORD, dThick:DWORD, hDefer:HANDLE, dHide:DWORD

  SetObject xsi
  ;Limits. If there is not enough space, the first pane gets its smallest size
  mov ebx, $32($OCall(xsi.GetLength))
  mov eax, ebx
  sub eax, [xsi].sdMin2
  sMin eax, [xsi].sdPos, eax
  sMax eax, [xsi].sdMin1, eax
  sMin eax, ebx, eax
  .if [xsi].dCollapsed == 1
    xor eax, eax
  .elseif [xsi].dCollapsed == 2
    mov eax, ebx
  .else
    mov [xsi].sdPos, eax
  .endif
  mov sdBar, eax
  mov dThick, $32($OCall(xsi.GetThickness))
  CloneRect Bar, [xsi].Area, xax
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov eax, sdBar
    add eax, Bar.top
    mov Bar.top, eax
    add eax, dThick
    mov Bar.bottom, eax
  .else
    mov eax, sdBar
    add eax, Bar.left
    mov Bar.left, eax
    add eax, dThick
    mov Bar.right, eax
  .endif

  mov hDefer, $invoke(BeginDeferWindowPos, 3)
  .if [xsi].hPane1 != 0
    CloneRect Rct, [xsi].Area, xax
    .ifBitSet [xsi].dStyle, NSPS_HORZ
      m2m Rct.bottom, Bar.top, eax
    .else
      m2m Rct.right, Bar.left, eax
    .endif
    xor eax, eax
    .if [xsi].dCollapsed == 1
      inc eax
    .endif
    mov dHide, eax
    mov hDefer, $OCall(xsi.PlacePane, hDefer, [xsi].hPane1, addr Rct, dHide)
  .endif
  .if [xsi].hPane2 != 0
    CloneRect Rct, [xsi].Area, xax
    .ifBitSet [xsi].dStyle, NSPS_HORZ
      m2m Rct.top, Bar.bottom, eax
    .else
      m2m Rct.left, Bar.right, eax
    .endif
    xor eax, eax
    .if [xsi].dCollapsed == 2
      inc eax
    .endif
    mov dHide, eax
    mov hDefer, $OCall(xsi.PlacePane, hDefer, [xsi].hPane2, addr Rct, dHide)
  .endif
  mov hDefer, $OCall(xsi.PlacePane, hDefer, [xsi].hWnd, addr Bar, FALSE)
  .if hDefer != 0
    invoke EndDeferWindowPos, hDefer
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.PlacePane
; Purpose:    Add a window to the common movement.
; Arguments:  Arg1: HANDLE of BeginDeferWindowPos.
;             Arg2: Window HANDLE.
;             Arg3: -> RECT, client coordinates of the parent.
;             Arg4: TRUE = hide it, its place stays.
; Return:     xax = New HANDLE.

Method NeoSplitter.PlacePane, uses xbx, hDefer:HANDLE, hWindow:HWND, pRect:PRECT, dHidden:DWORD
  local sdWidth:SDWORD, sdHeight:SDWORD, sdX:SDWORD, sdY:SDWORD

  mov xbx, pRect
  .if dHidden != FALSE
    invoke DeferWindowPos, hDefer, hWindow, 0, 0, 0, 0, 0, SWP_NOZORDER or SWP_NOACTIVATE or \
                           SWP_NOMOVE or SWP_NOSIZE or SWP_HIDEWINDOW
  .else
    mov eax, [xbx].RECT.left
    mov sdX, eax
    mov ecx, [xbx].RECT.right
    sub ecx, eax
    mov sdWidth, ecx
    mov eax, [xbx].RECT.top
    mov sdY, eax
    mov ecx, [xbx].RECT.bottom
    sub ecx, eax
    mov sdHeight, ecx
    invoke DeferWindowPos, hDefer, hWindow, 0, sdX, sdY, sdWidth, sdHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.Toggle
; Purpose:    Double click or Enter: hide the smaller pane or show it again.
; Arguments:  None.
; Return:     Nothing.

Method NeoSplitter.Toggle, uses xsi
  SetObject xsi
  .if [xsi].dCollapsed != 0
    OCall xsi.Collapse, 0
  .elseif !([xsi].dStyle & NSPS_NOCOLLAPSE)
    OCall xsi.UpdateArea
    OCall xsi.GetLength
    shr eax, 1
    mov ecx, 1
    .if SDWORD ptr eax < [xsi].sdPos
      inc ecx
    .endif
    mov eax, ecx
    OCall xsi.Collapse, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.UpdateArea
; Purpose:    Find the area of both panes, unless the parent has set it with NSPM_SETAREA.
; Arguments:  None.
; Return:     Nothing.

Method NeoSplitter.UpdateArea, uses xsi
  local Rct:RECT, Own:RECT

  SetObject xsi
  .if [xsi].dAreaSet == FALSE
    OCall xsi.GetPlace, [xsi].hWnd, addr Own
    CloneRect [xsi].Area, Own, xax
    .if [xsi].hPane1 != 0 && [xsi].dCollapsed != 1
      OCall xsi.GetPlace, [xsi].hPane1, addr Rct
      invoke UnionRect, addr [xsi].Area, addr [xsi].Area, addr Rct
    .endif
    .if [xsi].hPane2 != 0 && [xsi].dCollapsed != 2
      OCall xsi.GetPlace, [xsi].hPane2, addr Rct
      invoke UnionRect, addr [xsi].Area, addr [xsi].Area, addr Rct
    .endif
    mov eax, Own.left
    sub eax, [xsi].Area.left
    .ifBitSet [xsi].dStyle, NSPS_HORZ
      mov eax, Own.top
      sub eax, [xsi].Area.top
    .endif
    mov [xsi].sdPos, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSplitter.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSplitterClass, $MethodAddr(NeoSplitter.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSplitter.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSplitter.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSplitterID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
