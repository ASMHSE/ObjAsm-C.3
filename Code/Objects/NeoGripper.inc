; ==================================================================================================
; Title:      NeoGripper.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoGripper objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - NeoWindow, NeoDialog and NeoStatusBar use this control for their size grip.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoGripperClass, "OAC_NeoGripper"
else
  externdef szNeoGripperClass:CHR                       ;Defined in the object library
endif

DEF_NEOGRIPPER        textequ <DEF_NEOCONTROL>

;Metrics at 96 DPI
NEO_GRIPPER_MOUSE     equ   16                          ;Side of the control
NEO_GRIPPER_TOUCH     equ   28                          ;Side of the control in touch mode


; --------------------------------------------------------------------------------------------------
; Object:     NeoGripper
; Purpose:    Implement a size grip for the lower right corner of a window.
; Notes:      - Pulling it changes the size of the top level window, which needs the style WS_THICKFRAME.
;             - It is a filled triangle in the colors of the theme: border, border of a hot control under the
;               mouse, accent while it is pulled. It keeps a distance of 4 pixels (96 DPI) to the edges, so
;               that the rounded window corners of Windows 11 don't cut it off.
;             - A NeoWindow with SetSizeGrip, a NeoDialog with WS_THICKFRAME and a NeoStatusBar with
;               SBARS_SIZEGRIP create and place the control themselves. The program only has to load the
;               object: MakeObjects NeoGripper.
;             - The owner of any other NeoGripper calls Place at the end of its layout. The control then goes to
;               the lower right corner of its parent and hides itself as long as the window is maximized or
;               has a fixed size. It is in front of the controls that are in the corner too. If there are none,
;               it is behind all others, so that the arrow keys in a group of controls don't meet it.
;             - It never gets the keyboard focus. The system menu has a command to change the size with the
;               keyboard.
;             - Don't use an own NeoGripper together with NeoWindow.SetSizeGrip or SBARS_SIZEGRIP.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoGripper", 0, x, y, w, h

Object NeoGripper, NeoGripperID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  VirtualMethod     Place,          DWORD
  VirtualMethod     PlaceAt,        DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGrip,         WM_NEO_GRIP
  VirtualEvent      OnSetCursor,    WM_SETCURSOR

  DefineVariable    dPulled,        DWORD,      FALSE   ;TRUE while Windows changes the size
  DefineVariable    BackColor,      COLORREF,   CLR_INVALID ;Background, CLR_INVALID = dBackColor

  DefineVariable    Shape,          POINT,      {0, 0}  ;Size the window region was made for

  RedefineVariable  pClassName,     offset szNeoGripperClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

UIA_ThumbControlTypeId        equ   50027

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoGripper.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  SetObject xcx
  mov xbx, pInfo
  ACall xcx.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ThumbControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.GetIdealSize
; Purpose:    Return the best size of the control.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoGripper.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  mov eax, NEO_GRIPPER_MOUSE
  mov xcx, [xsi].pTheme
  .if xcx != NULL && ([xcx].$Obj(NeoTheme).dState & NTS_TOUCH)
    mov eax, NEO_GRIPPER_TOUCH
  .endif
  OCall xsi.Scale, eax
  mov [xbx].POINT.x, eax
  mov [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.OnGrip
; Purpose:    Event procedure for WM_NEO_GRIP message, sent by the window that owns the control.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> NEO_GRIP_INFO.
; Return:     eax = Zero.

Method NeoGripper.OnGrip, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  assume xbx:PNEO_GRIP_INFO
  mov xax, [xbx].pTheme
  .if xax != NULL && xax != [xsi].pTheme
    OCall xsi.SetTheme, [xbx].pTheme
  .endif
  mov eax, [xbx].dBackColor
  mov ecx, [xbx].BackColor
  .if eax != [xsi].dBackColor || ecx != [xsi].BackColor
    mov [xsi].dBackColor, eax
    mov [xsi].BackColor, ecx
    OCall xsi.Invalidate
  .endif
  OCall xsi.PlaceAt, [xbx].dShow, [xbx].dInset
  assume xbx:NOTHING
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoGripper.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
  .else
    invoke LoadCursor, 0, IDC_SIZENWSE
    invoke SetCursor, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.Paint
; Purpose:    Paint the triangle. Its corner is rounded a little.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoGripper.Paint, uses xbx xsi, pRect:PRECT
  local Points[5]:PXC_POINT, r4Unit:REAL4, r4Right:REAL4, r4Bottom:REAL4, dColor:COLORREF

  SetObject xsi
  mov xbx, pRect
  .if [xsi].BackColor != CLR_INVALID
    OCall xsi.FillBox, xbx, 0, [xsi].BackColor
  .endif
  mov eax, NTC_BORDER
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_BORDER_DISABLED
  .elseif [xsi].dPulled != FALSE
    mov eax, NTC_ACCENT
  .elseif [xsi].dHotPart != NEO_PART_NONE
    mov eax, NTC_BORDER_HOT
  .endif
  OCall xsi.GetColor, eax
  or eax, 0FF000000h
  mov dColor, eax

  fild [xsi].dDpi
  fmul $CReal4(0.010416667)                             ;1/96
  fstp r4Unit
  fld r4Unit
  fmul $CReal4(4.0)                                     ;Distance to the edges
  fadd $CReal4(0.5)                                     ;PixelCanvas: x.0 = center of a pixel
  fld st(0)
  fisubr [xbx].RECT.right
  fstp r4Right
  fisubr [xbx].RECT.bottom
  fstp r4Bottom

  fld r4Unit
  fmul $CReal4(8.5)
  fsubr r4Right
  fstp Points[0*sizeof(PXC_POINT)].x
  m2m Points[0*sizeof(PXC_POINT)].y, r4Bottom, eax
  m2m Points[1*sizeof(PXC_POINT)].x, r4Right, eax
  fld r4Unit
  fmul $CReal4(8.5)
  fsubr r4Bottom
  fstp Points[1*sizeof(PXC_POINT)].y
  m2m Points[2*sizeof(PXC_POINT)].x, r4Right, eax
  fld r4Unit
  fmul $CReal4(2.5)
  fsubr r4Bottom
  fstp Points[2*sizeof(PXC_POINT)].y
  fld r4Unit
  fmul $CReal4(0.73)
  fsubr r4Right
  fstp Points[3*sizeof(PXC_POINT)].x
  fld r4Unit
  fmul $CReal4(0.73)
  fsubr r4Bottom
  fstp Points[3*sizeof(PXC_POINT)].y
  fld r4Unit
  fmul $CReal4(2.5)
  fsubr r4Right
  fstp Points[4*sizeof(PXC_POINT)].x
  m2m Points[4*sizeof(PXC_POINT)].y, r4Bottom, eax
  OCall [xsi].Canvas::PixelCanvas.FillSmoothPolygon, addr Points, lengthof Points, dColor, PXC_FILL_WINDING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.PartPress
; Purpose:    The mouse button was pressed: Windows changes the size of the top level window until the button
;             is released.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoGripper.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  mov xbx, [xsi].hWnd
  m2z [xsi].dPressedPart                                ;First, so that it is not a lost capture
  invoke ReleaseCapture
  mov xdi, $invoke(GetAncestor, xbx, GA_ROOT)
  invoke GetWindowLongPtr, xdi, GWL_STYLE
  .if (eax & WS_THICKFRAME) && !(eax & WS_MAXIMIZE)
    mov [xsi].dPulled, TRUE
    OCall xsi.Invalidate
    invoke GetMessagePos
    invoke SendMessage, xdi, WM_NCLBUTTONDOWN, HTBOTTOMRIGHT, xax ;Returns when the button is released
    invoke GetWindowLongPtr, xbx, GWLP_USERDATA
    .if xax == xsi                                      ;The window can be closed in the meantime
      m2z [xsi].dPulled
      m2z [xsi].dHotPart
      BitClr [xsi].dCtlState, NEOS_HOT
      OCall xsi.Invalidate
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.Place
; Purpose:    Move the control to the lower right corner of its parent. It is hidden if the size of the top
;             level window can't be changed. Call it whenever the size of the parent has changed.
; Arguments:  Arg1: FALSE = hide it, e.g. in a view of the window without a grip.
; Return:     Nothing.

Method NeoGripper.Place,, dShow:DWORD
  SetObject xcx
  OCall xcx.PlaceAt, dShow, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. Give the focus to the next control: the arrow keys can
;             come here if the control is in front of others.
; Arguments:  Arg1: wParam.
;             Arg2: lParam.
; Return:     eax = 0.

Method NeoGripper.OnSetFocus, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $invoke(GetParent, [xsi].hWnd)
  invoke GetNextDlgTabItem, xbx, [xsi].hWnd, FALSE
  .if xax != 0 && xax != [xsi].hWnd
    invoke SetFocus, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.PlaceAt
; Purpose:    Move the control to the lower right corner of its parent, see Place.
; Arguments:  Arg1: FALSE = hide it.
;             Arg2: Distance to the edges of the parent in pixels.
; Return:     Nothing.

Method NeoGripper.PlaceAt, uses xbx xdi xsi, dShow:DWORD, dInset:DWORD
  local Need:POINT, Rct:RECT, Other:RECT, hAfter:HWND, dFlags:DWORD, hParentWnd:HWND
  local Pts[5]:POINT

  SetObject xsi
  mov xbx, [xsi].hWnd
  .if xbx != 0
    mov dFlags, SWP_NOACTIVATE or SWP_HIDEWINDOW
    .if dShow != FALSE
      invoke GetAncestor, xbx, GA_ROOT
      mov xcx, xax
      invoke GetWindowLongPtr, xcx, GWL_STYLE
      .if (eax & WS_THICKFRAME) && !(eax & WS_MAXIMIZE)
        mov dFlags, SWP_NOACTIVATE or SWP_SHOWWINDOW
      .endif
    .endif
    OCall xsi.GetIdealSize, addr Need
    mov hParentWnd, $invoke(GetParent, xbx)
    invoke GetClientRect, hParentWnd, addr Rct
    mov eax, dInset
    sub Rct.right, eax
    sub Rct.bottom, eax
    mov eax, Rct.right
    sub eax, Need.x
    mov Rct.left, eax
    mov eax, Rct.bottom
    sub eax, Need.y
    mov Rct.top, eax

    ;The empty upper left corner is not part of the window, a button there stays complete
    mov eax, Need.x
    mov ecx, Need.y
    .if eax != [xsi].Shape.x || ecx != [xsi].Shape.y
      mov [xsi].Shape.x, eax
      mov [xsi].Shape.y, ecx
      mov Pts[1*sizeof(POINT)].x, eax
      mov Pts[2*sizeof(POINT)].x, eax
      mov Pts[2*sizeof(POINT)].y, ecx
      mov Pts[3*sizeof(POINT)].y, ecx
      shr eax, 1
      shr ecx, 1
      mov Pts[0].x, eax
      mov Pts[4*sizeof(POINT)].y, ecx
      xor eax, eax
      mov Pts[0].y, eax
      mov Pts[1*sizeof(POINT)].y, eax
      mov Pts[3*sizeof(POINT)].x, eax
      mov Pts[4*sizeof(POINT)].x, eax
      invoke CreatePolygonRgn, addr Pts, 5, WINDING
      .if xax != 0
        invoke SetWindowRgn, xbx, xax, TRUE             ;Windows owns the region now
      .endif
    .endif

    ;Other controls in the corner must not paint over it
    mov hAfter, HWND_BOTTOM
    .if dFlags & SWP_SHOWWINDOW
      mov xdi, $invoke(GetWindow, xbx, GW_HWNDFIRST)
      .while xdi != 0
        .if xdi != xbx
          invoke GetWindowLongPtr, xdi, GWL_STYLE
          .if eax & WS_VISIBLE
            invoke GetWindowRect, xdi, addr Other
            invoke MapWindowPoints, HWND_DESKTOP, hParentWnd, addr Other, 2
            invoke IntersectRect, addr Other, addr Other, addr Rct
            .if eax != FALSE                            ;The cut corner is free for other controls
              mov eax, Other.right
              sub eax, Rct.left
              add eax, Other.bottom
              sub eax, Rct.top
              mov ecx, Need.x
              shr ecx, 1
              cmp eax, ecx
              setg al
              movzx eax, al
            .endif
            .if eax != FALSE
              mov hAfter, HWND_TOP
              invoke GetWindowLongPtr, xdi, GWL_STYLE
              .if !(eax & WS_CLIPSIBLINGS)
                or eax, WS_CLIPSIBLINGS
                invoke SetWindowLongPtr, xdi, GWL_STYLE, xax
              .endif
            .endif
          .endif
        .endif
        mov xdi, $invoke(GetWindow, xdi, GW_HWNDNEXT)
      .endw
    .endif
    invoke SetWindowPos, xbx, hAfter, Rct.left, Rct.top, Need.x, Need.y, dFlags
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoGripper.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoGripperClass, $MethodAddr(NeoGripper.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGripper.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoGripper.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoGripperID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
