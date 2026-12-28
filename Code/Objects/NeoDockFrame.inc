; ==================================================================================================
; Title:      NeoDockFrame.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDockFrame objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDockFrameClass, "OAC_NeoDockFrame"
else
  externdef szNeoDockFrameClass:CHR                     ;Defined in the object library
endif

;Messages to the dock, wParam = window HANDLE of the frame. Only for NeoDock
NDFM_LAYOUT           equ   WM_USER + 40                ;Arrange the content
NDFM_CLOSE            equ   WM_USER + 41                ;The user closes the frame
NDFM_GONE             equ   WM_USER + 42                ;The frame is destroyed
NDFM_MOVE             equ   WM_USER + 43                ;The user moves it, lParam = NDFA_xxx
NDFM_DOCK             equ   WM_USER + 44                ;Put the content back into the dock
NDFM_SIZE             equ   WM_USER + 45                ;lParam = new width or height of a hidden pane

;Steps of a movement
NDFA_MOVE             equ   0
NDFA_DROP             equ   1
NDFA_CANCEL           equ   2

; --------------------------------------------------------------------------------------------------
; Object:     NeoDockFrame
; Purpose:    Implement the window around a pane that is not in the arrangement of a NeoDock: a
;             floating
;             window with a caption, or the area that opens from the side for a hidden pane. Only
;             for
;             NeoDock.
; Notes:      - It does nothing by itself. The dock arranges the content and decides what happens.
;             - Messages of the content go to the dock, that sends them to its parent.

Object NeoDockFrame, NeoDockFrameID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnClose,        WM_CLOSE
  VirtualEvent      OnEnterMove,    WM_ENTERSIZEMOVE
  VirtualEvent      OnExitMove,     WM_EXITSIZEMOVE
  VirtualEvent      OnGetMinMax,    WM_GETMINMAXINFO
  VirtualEvent      OnMouseActivate, WM_MOUSEACTIVATE
  VirtualEvent      OnMoving,       WM_MOVING
  VirtualEvent      OnParentNotify, WM_PARENTNOTIFY
  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  RedefineMethod    OnContextMenu,  WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  RedefineMethod    OnNcLButtonDbl, WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  RedefineMethod    OnSysCommand,   WPARAM, LPARAM

  VirtualMethod     Attach,         HWND, DWORD

  DefineVariable    hDock,          HWND,       0
  DefineVariable    dSide,          DWORD,      0       ;NDKW_xxx where it opens, 0 = floating window
  DefineVariable    dMoved,         DWORD,      FALSE
  DefineVariable    Start,          RECT,       {}      ;Position before it is moved
  DefineVariable    sdGrab,         SDWORD,     0       ;Edge - mouse

  RedefineVariable  pClassName,     offset szNeoDockFrameClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NDF_EDGE              equ   6                           ;Edge for sizing at 96 DPI
NDF_EDGE_TOUCH        equ   14
NDF_WIDTH             equ   140                         ;Smallest size of a floating window
NDF_HEIGHT            equ   90
NDF_SC_DOCK           equ   0E010h                      ;Command in the system menu

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.Attach
; Purpose:    Set the dock. Without it nothing is arranged.
; Arguments:  Arg1: Window HANDLE of the NeoDock.
;             Arg2: Side, NDKW_xxx, or 0 for a floating window.
; Return:     Nothing.


Method NeoDockFrame.Attach, uses xbx xsi, hOwner:HWND, dWhere:DWORD
  SetObject xsi
  m2m [xsi].hDock, hOwner, xax
  m2m [xsi].dSide, dWhere, eax
  .if eax == 0
    ;For the keyboard: Alt+Space
    mov xbx, $invoke(GetSystemMenu, [xsi].hWnd, FALSE)
    .if xax != 0
      invoke AppendMenu, xbx, MF_SEPARATOR, 0, NULL
      invoke AppendMenu, xbx, MF_STRING, NDF_SC_DOCK, $OfsCStr("&Dock again")
    .endif
  .endif
  OCall xsi.Layout
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.


Method NeoDockFrame.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  SetObject xcx
  mov xbx, pInfo
  ACall xcx.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_PaneControlTypeId
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.Layout
; Purpose:    Let the dock arrange the content.
; Arguments:  None.
; Return:     Nothing.


Method NeoDockFrame.Layout, uses xsi
  SetObject xsi
  .if [xsi].hDock != 0
    invoke SendMessage, [xsi].hDock, NDFM_LAYOUT, [xsi].hWnd, 0
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnClose
; Purpose:    Event procedure for WM_CLOSE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnClose, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hDock != 0
    invoke PostMessage, [xsi].hDock, NDFM_CLOSE, [xsi].hWnd, 0
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnContextMenu, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hWnd || [xsi].hDock == 0
    ACall xsi.OnContextMenu, wParam, lParam
  .else
    invoke SendMessage, [xsi].hDock, WM_CONTEXTMENU, wParam, lParam ;It can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hDock != 0
    invoke SendMessage, [xsi].hDock, NDFM_GONE, [xsi].hWnd, 0
    m2z [xsi].hDock
  .endif
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnEnterMove
; Purpose:    Event procedure for WM_ENTERSIZEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnEnterMove, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetWindowRect, [xsi].hWnd, addr [xsi].Start
  m2z [xsi].dMoved
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnExitMove
; Purpose:    Event procedure for WM_EXITSIZEMOVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnExitMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  .if [xsi].dMoved != FALSE && [xsi].hDock != 0
    m2z [xsi].dMoved
    ;After Esc the window is where it was
    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov ebx, NDFA_DROP
    mov eax, Rct.left
    mov ecx, Rct.top
    .if eax == [xsi].Start.left && ecx == [xsi].Start.top
      mov ebx, NDFA_CANCEL
    .endif
    invoke SendMessage, [xsi].hDock, NDFM_MOVE, [xsi].hWnd, xbx ;It can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnGetMinMax
; Purpose:    Event procedure for WM_GETMINMAXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnGetMinMax, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if [xsi].dSide == 0
    mov [xbx].MINMAXINFO.ptMinTrackSize.x, $32($OCall(xsi.Scale, NDF_WIDTH))
    mov [xbx].MINMAXINFO.ptMinTrackSize.y, $32($OCall(xsi.Scale, NDF_HEIGHT))
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnMouseActivate
; Purpose:    Event procedure for WM_MOUSEACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MA_xxx. While a dialog is open the floating windows don't react either.


Method NeoDockFrame.OnMouseActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dSide == 0
    invoke GetWindow, [xsi].hWnd, GW_OWNER
    .if xax != 0
      invoke IsWindowEnabled, xax
      .if eax == FALSE
        mov eax, MA_NOACTIVATEANDEAT
        ExitMethod
      .endif
    .endif
  .endif
  OCall xsi.DefProc, WM_MOUSEACTIVATE, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnMoving
; Purpose:    Event procedure for WM_MOVING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = FALSE, the position stays.


Method NeoDockFrame.OnMoving, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].hDock != 0
    mov [xsi].dMoved, TRUE
    invoke SendMessage, [xsi].hDock, NDFM_MOVE, [xsi].hWnd, NDFA_MOVE
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnNcLButtonDbl
; Purpose:    Event procedure for WM_NCLBUTTONDBLCLK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. A double click on the caption docks the content again.


Method NeoDockFrame.OnNcLButtonDbl, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == HTCAPTION && [xsi].hDock != 0
    invoke PostMessage, [xsi].hDock, NDFM_DOCK, [xsi].hWnd, 0
    xor eax, eax
  .else
    ACall xsi.OnNcLButtonDbl, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnParentNotify
; Purpose:    Event procedure for WM_PARENTNOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockFrame.OnParentNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if WORD ptr wParam == WM_DESTROY && [xsi].hDock != 0
    invoke SendMessage, [xsi].hDock, WM_PARENTNOTIFY, wParam, lParam
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.


Method NeoDockFrame.OnSetCursor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hWnd && [xsi].dSide != 0
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if eax != NEO_PART_NONE || [xsi].dPressedPart != NEO_PART_NONE
      .if [xsi].dSide == NDKW_LEFT || [xsi].dSide == NDKW_RIGHT
        invoke LoadCursor, 0, IDC_SIZEWE
      .else
        invoke LoadCursor, 0, IDC_SIZENS
      .endif
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  invoke DefWindowProc, [xsi].hWnd, WM_SETCURSOR, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. The control that had the focus gets it back.


Method NeoDockFrame.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke IsChild, [xsi].hWnd, [xsi].hFocusCtrl
  .if eax != FALSE
    invoke SetFocus, [xsi].hFocusCtrl
  .else
    invoke GetNextDlgTabItem, [xsi].hWnd, 0, FALSE
    .if xax != 0 && xax != [xsi].hWnd
      invoke SetFocus, xax
    .endif
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.OnSysCommand
; Purpose:    Event procedure for WM_SYSCOMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Zero if handled.


Method NeoDockFrame.OnSysCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  and eax, 0FFF0h
  .if eax == NDF_SC_DOCK && [xsi].hDock != 0
    invoke PostMessage, [xsi].hDock, NDFM_DOCK, [xsi].hWnd, 0
    xor eax, eax
  .else
    ACall xsi.OnSysCommand, wParam, lParam
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.Paint
; Purpose:    Paint the edge of the area for a hidden pane.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.


Method NeoDockFrame.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, sdThick:SDWORD, dClr:COLORREF

  SetObject xsi
  .if [xsi].dSide != 0
    mov xbx, pRect
    CloneRect Rct, RECT ptr [xbx], xax
    mov edi, NTC_BORDER
    mov ebx, 1
    .if [xsi].dHotPart != NEO_PART_NONE || [xsi].dPressedPart != NEO_PART_NONE
      mov edi, NTC_ACCENT
      mov ebx, 3
    .endif
    mov sdThick, $32($OCall(xsi.Scale, ebx))
    mov dClr, $32($OCall(xsi.GetColor, edi))
    mov ecx, sdThick
    .if [xsi].dSide == NDKW_LEFT
      mov eax, Rct.right
      sub eax, ecx
      mov Rct.left, eax
    .elseif [xsi].dSide == NDKW_RIGHT
      mov eax, Rct.left
      add eax, ecx
      mov Rct.right, eax
    .elseif [xsi].dSide == NDKW_TOP
      mov eax, Rct.bottom
      sub eax, ecx
      mov Rct.top, eax
    .else
      mov eax, Rct.top
      add eax, ecx
      mov Rct.bottom, eax
    .endif
    OCall xsi.FillBox, addr Rct, 0, dClr
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.PartAt
; Purpose:    Find the edge for sizing.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = 1 or NEO_PART_NONE.


Method NeoDockFrame.PartAt, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local CRect:RECT

  SetObject xsi
  xor ebx, ebx
  .if [xsi].dSide != 0
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mov edi, NDF_EDGE
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
      mov edi, NDF_EDGE_TOUCH
    .endif
    mov edi, $32($OCall(xsi.Scale, edi))
    mov eax, sdX
    mov ecx, CRect.right
    .if [xsi].dSide == NDKW_TOP || [xsi].dSide == NDKW_BOTTOM
      mov eax, sdY
      mov ecx, CRect.bottom
    .endif
    .if [xsi].dSide == NDKW_LEFT || [xsi].dSide == NDKW_TOP
      sub ecx, edi
      .if SDWORD ptr eax >= ecx
        inc ebx
      .endif
    .elseif SDWORD ptr eax < edi
      inc ebx
    .endif
  .endif
  .if ebx != 0
    mov eax, 1
  .else
    mov eax, NEO_PART_NONE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.PartDrag
; Purpose:    The mouse was moved while the edge is pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.


Method NeoDockFrame.PartDrag, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local CRect:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  .if [xsi].dSide == NDKW_LEFT
    mov ebx, sdX
  .elseif [xsi].dSide == NDKW_RIGHT
    mov ebx, CRect.right
    sub ebx, sdX
  .elseif [xsi].dSide == NDKW_TOP
    mov ebx, sdY
  .else
    mov ebx, CRect.bottom
    sub ebx, sdY
  .endif
  add ebx, [xsi].sdGrab
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .endif
  invoke SendMessage, [xsi].hDock, NDFM_SIZE, [xsi].hWnd, xbx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.PartPress
; Purpose:    The edge was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.


Method NeoDockFrame.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local CRect:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  .if [xsi].dSide == NDKW_LEFT
    mov eax, CRect.right
    sub eax, sdX
  .elseif [xsi].dSide == NDKW_RIGHT
    mov eax, sdX
  .elseif [xsi].dSide == NDKW_TOP
    mov eax, CRect.bottom
    sub eax, sdY
  .else
    mov eax, sdY
  .endif
  mov [xsi].sdGrab, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.


Method NeoDockFrame.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDockFrameClass, $MethodAddr(NeoDockFrame.WndProc)
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockFrame.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE. Messages of the content go to the dock.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.


Method NeoDockFrame.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  mov eax, uMsg
  .if eax == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDockFrameID
  .elseif eax == WM_COMMAND && wParam == IDCANCEL && lParam == 0
    ;Esc in a floating window goes back to the main window, it doesn't close a dialog
    invoke GetWindow, pSelf, GW_OWNER
    .if xax != 0
      invoke SetActiveWindow, xax
    .endif
    xor eax, eax
    ExitMethod
  .elseif eax == WM_COMMAND || eax == WM_NOTIFY || eax == WM_DRAWITEM || eax == WM_MEASUREITEM || \
          eax == WM_COMPAREITEM || eax == WM_DELETEITEM || eax == WM_HSCROLL || eax == WM_VSCROLL || \
          (eax >= WM_CTLCOLORMSGBOX && eax <= WM_CTLCOLORSTATIC)
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA
    .if xax != NULL && [xax].$Obj(NeoDockFrame).hDock != 0
      invoke SendMessage, [xax].$Obj(NeoDockFrame).hDock, uMsg, wParam, lParam
      ExitMethod
    .endif
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
