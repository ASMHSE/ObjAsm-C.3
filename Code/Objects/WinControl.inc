; ==================================================================================================
; Title:      WinControl.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of base object for common controls Version 5.81.
;             Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - WM_SETTINGCHANGE, WM_SYSCOLORCHANGE and WM_THEMECHANGED reach the control again.
;                 The WinPrimer events of these messages (forward to the child windows,
;                 DefWindowProc) took them away from the original control procedure: the control
;                 kept the theme data and colors of its creation. After a visual style change at
;                 runtime (high contrast on/off) a statusbar painted nothing at all and a rebar
;                 left its band gaps unpainted. Started in the new style they were correct.
; ==================================================================================================


;WCTRL_RESOURCE      equ     BIT00

; --------------------------------------------------------------------------------------------------
; Object:     WinControl
; Purpose:    This object is the ancestor of all Windows control wrapper objects and implements
;             the basic methods, common for all descendant objects.
;             Getting OS controls is done using subclassing. First, the control is created,
;             returning a Window HANDLE and then the message processing loop is redirected to the
;             object dispatching method. If no matching message ID is found, the message is passed
;             to the original control message handler.

Object WinControl, WinControlID, WinPrimer
  VirtualMethod     Dispatch,       HWND, DWORD, WPARAM, LPARAM
  VirtualMethod     GetHeight
  VirtualMethod     GetWidth
  VirtualAbstract   WndProc,        DWORD, WPARAM, LPARAM

  RedefineMethod    OnSettingChange,  WPARAM, LPARAM    ;WinPrimer events: to the control
  RedefineMethod    OnSysColorChange, WPARAM, LPARAM
  RedefineMethod    OnThemeChanged,   WPARAM, LPARAM

  DefineVariable    pPrevWndProc,   POINTER,    NULL
ObjectEnd


; ==================================================================================================

if IMPLEMENT

; --------------------------------------------------------------------------------------------------
; Method:     WinControl.Dispatch
; Purpose:    Processing of window messages. Before invoking it, the window must be subclassed.
; Arguments:  Arg1: Window handle.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     eax = This value is the result of the message processing and depends on the msg ID.

Method WinControl.Dispatch, uses xsi, hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  DispatchEvent <CallWindowProc, [xsi].pPrevWndProc, hWnd>    ;xsi -> Object instance
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  WinControlPass
; Purpose:    Pass a message to the original control procedure (DefWindowProc if there is none).
; Arguments:  Arg1: -> WinControl.
;             Arg2: Message identifier.
;             Arg3: First message parameter.
;             Arg4: Second message parameter.
; Return:     xax = Result of the control procedure.

WinControlPass proc uses xsi pWinCtl:POINTER, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  mov xsi, pWinCtl                                      ;Not xcx: first INVOKE argument (64 bit)
  .if [xsi].$Obj(WinControl).pPrevWndProc != NULL
    invoke CallWindowProc, [xsi].$Obj(WinControl).pPrevWndProc, [xsi].$Obj(WinControl).hWnd, \
                           uMsg, wParam, lParam
  .else
    invoke DefWindowProc, [xsi].$Obj(WinControl).hWnd, uMsg, wParam, lParam
  .endif
  ret
WinControlPass endp

; --------------------------------------------------------------------------------------------------
; Method:     WinControl.OnSettingChange, WinControl.OnSysColorChange, WinControl.OnThemeChanged
; Purpose:    Event handlers for WM_SETTINGCHANGE, WM_SYSCOLORCHANGE and WM_THEMECHANGED.
;             The control itself must see them (metrics, colors, theme data). Windows sends
;             WM_SYSCOLORCHANGE and WM_SETTINGCHANGE only to top level windows; the owner window
;             forwards them (WinPrimer) to all its descendants, which includes the child windows of
;             a control (e.g. the toolbars of a rebar). They are not forwarded again here.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the control procedure.

Method WinControl.OnSettingChange,, wParam:WPARAM, lParam:LPARAM
  invoke WinControlPass, pSelf, WM_SETTINGCHANGE, wParam, lParam
MethodEnd

Method WinControl.OnSysColorChange,, wParam:WPARAM, lParam:LPARAM
  invoke WinControlPass, pSelf, WM_SYSCOLORCHANGE, wParam, lParam
MethodEnd

Method WinControl.OnThemeChanged,, wParam:WPARAM, lParam:LPARAM
  invoke WinControlPass, pSelf, WM_THEMECHANGED, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinControl.GetHeight
; Purpose:    Return the control height in pixels.
; Arguments:  None.
; Return:     eax = Height.

Method WinControl.GetHeight
  local WndRect:RECT

  SetObject xcx
  invoke GetWindowRect, [xcx].hWnd, addr WndRect
  mov eax, WndRect.bottom
  sub eax, WndRect.top
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     WinControl.GetWidth
; Purpose:    Return the control width in pixels.
; Arguments:  None.
; Return:     eax = Width.

Method WinControl.GetWidth
  local WndRect:RECT

  SetObject xcx
  invoke GetWindowRect, [xcx].hWnd, addr WndRect
  mov eax, WndRect.right
  sub eax, WndRect.left
MethodEnd

endif
