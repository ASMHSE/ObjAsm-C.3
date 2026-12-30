; ==================================================================================================
; Title:      NeoDockSplit.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDockSplit objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDockSplitClass, "OAC_NeoDockSplit"
else
  externdef szNeoDockSplitClass:CHR                     ;Defined in the object library
endif

;Notification to the dock
NDSN_DONE             equ   -3002                       ;The user has released the bar at another place

; --------------------------------------------------------------------------------------------------
; Object:     NeoDockSplit
; Purpose:    Implement the bar between two panes of a NeoDock. Only for NeoDock.
; Notes:      - The bar knows no windows (NSPM_SETPANES), because each side can be divided again. The dock
;               places the panes when it gets NSPN_MOVED.
;             - A double click gives both sides the same size, no side is hidden.

Object NeoDockSplit, NeoDockSplitID, NeoSplitter
  RedefineMethod    MoveTo,         SDWORD
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    Toggle
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM
  StaticMethod      Mark,           DWORD
  StaticMethod      SetPlace,       PRECT, SDWORD, SDWORD
  RedefineMethod    Startup

  DefineVariable    dMarked,        DWORD,      FALSE   ;The arrow keys move it
  DefineVariable    sdStart,        SDWORD,     0       ;Position before it was dragged

  RedefineVariable  pClassName,     offset szNeoDockSplitClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.Mark
; Purpose:    Show the bar as if the mouse were over it.
; Arguments:  Arg1: TRUE or FALSE.
; Return:     Nothing.

Method NeoDockSplit.Mark, uses xsi, dMark:DWORD
  SetObject xsi
  mov eax, dMark
  .if eax != [xsi].dMarked
    mov [xsi].dMarked, eax
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.MoveTo
; Purpose:    Move the bar and the panes beside it. Nothing is drawn until everything is in place, otherwise
;             Windows moves the old picture of the panes first.
; Arguments:  Arg1: Wanted size of the first pane in pixels.
; Return:     Nothing.

Method NeoDockSplit.MoveTo, uses xbx xdi xsi, sdPosition:SDWORD
  local Rct:RECT, hBar:HWND, dVisible:DWORD, sdOld:SDWORD

  SetObject xsi
  mov xdi, $invoke(GetParent, [xsi].hWnd)
  m2m hBar, [xsi].hWnd, xax
  m2m sdOld, [xsi].sdPos, eax
  CloneRect Rct, [xsi].Area, xax
  mov dVisible, $32($invoke(IsWindowVisible, xdi))
  .if eax != FALSE
    invoke SendMessage, xdi, WM_SETREDRAW, FALSE, 0
  .endif
  ACall xsi.MoveTo, sdPosition
  .if dVisible != FALSE
    invoke SendMessage, xdi, WM_SETREDRAW, TRUE, 0
    invoke IsWindow, hBar
    .if eax != FALSE
      mov eax, [xsi].sdPos
      .if eax != sdOld
        invoke RedrawWindow, xdi, addr Rct, 0, RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or \
                                               RDW_ALLCHILDREN or RDW_UPDATENOW
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.Paint
; Purpose:    Paint the bar.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoDockSplit.Paint, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov ebx, [xsi].dHotPart
  .if [xsi].dMarked != FALSE
    mov [xsi].dHotPart, 1
  .endif
  ACall xsi.Paint, pRect
  mov [xsi].dHotPart, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.PartPress
; Purpose:    The mouse button was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoDockSplit.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  ACall xsi.PartPress, dPart, sdX, sdY
  m2m [xsi].sdStart, [xsi].sdPos, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.PartRelease
; Purpose:    The mouse button was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing.

Method NeoDockSplit.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  ACall xsi.PartRelease, dPart, dInside
  mov eax, [xsi].sdPos
  .if eax != [xsi].sdStart
    OCall xsi.SendNotify, NULL, NDSN_DONE               ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.SetPlace
; Purpose:    The dock places the bar.
; Arguments:  Arg1: -> RECT of the bar and both sides, client coordinates of the dock.
;             Arg2: Size of the first side in pixels.
;             Arg3: Smallest size of a side in pixels.
; Return:     Nothing.

Method NeoDockSplit.SetPlace, uses xbx xsi, pArea:PRECT, sdFirst:SDWORD, sdSmall:SDWORD
  local sdX:SDWORD, sdY:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  mov xbx, pArea
  CloneRect [xsi].Area, RECT ptr [xbx], xax
  mov [xsi].dAreaSet, TRUE
  m2m [xsi].sdPos, sdFirst, eax
  m2m [xsi].sdMin1, sdSmall, eax
  mov [xsi].sdMin2, eax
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
  OCall xsi.GetThickness
  mov ecx, sdFirst
  .ifBitSet [xsi].dStyle, NSPS_HORZ
    mov sdHeight, eax
    add sdY, ecx
  .else
    mov sdWidth, eax
    add sdX, ecx
  .endif
  invoke SetWindowPos, [xsi].hWnd, NULL, sdX, sdY, sdWidth, sdHeight, SWP_NOZORDER or SWP_NOACTIVATE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDockSplit.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDockSplitClass, $MethodAddr(NeoDockSplit.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.Toggle
; Purpose:    Double click: both sides get the same size.
; Arguments:  None.
; Return:     Nothing.

Method NeoDockSplit.Toggle, uses xsi
  SetObject xsi
  OCall xsi.GetLength
  shr eax, 1
  OCall xsi.MoveTo, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockSplit.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoDockSplit.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDockSplitID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
