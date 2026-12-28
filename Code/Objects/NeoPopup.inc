; ==================================================================================================
; Title:      NeoPopup.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoPopup objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoPopupClass, "OAC_NeoPopup"
else
  externdef szNeoPopupClass:CHR                             ;Defined in the object library
endif

WM_NEO_POPUPEND       equ   0BFEFh                      ;Sent to the host: click outside of the popup
NEO_POPUP_RING        equ   3                           ;Focus ring space of the content at 96 DPI


; --------------------------------------------------------------------------------------------------
; Object:     NeoPopup
; Purpose:    Implement the window that opens below a control, e.g. the list of a combo box.
; Notes:      - The host is the control that opens the popup. It keeps the focus all the time.
;             - hContent is a control inside of the popup. It fills the popup, the space for its focus
;               ring is outside. Its WM_COMMAND messages are forwarded to the host.
;             - A click outside of popup and host sends WM_NEO_POPUPEND to the host, which should call
;               Close then. The host should also call it when it loses the focus.
;             - Only one popup is open at the same time in a thread.

Object NeoPopup, NeoPopupID, NeoWindow
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND
  RedefineMethod    Layout
  VirtualMethod     Close
  StaticMethod      HookProc,       WPARAM, LPARAM
  VirtualMethod     Open,           PRECT, DWORD, DWORD
  StaticMethod      Startup

  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnMouseActivate,WM_MOUSEACTIVATE
  VirtualEvent      OnNcDestroy,    WM_NCDESTROY

  DefineVariable    hHost,          HWND,       0
  DefineVariable    hContent,       HWND,       0
  DefineVariable    dOpen,          DWORD,      FALSE
  RedefineVariable  dBackColor,     NTC_FACE
ObjectEnd


; ==================================================================================================

if IMPLEMENT

externdef hNeoPopupHook:HANDLE
externdef pNeoPopupOpen:POINTER

.data
align ALIGN_DATA
hNeoPopupHook         HANDLE    0
pNeoPopupOpen         POINTER   NULL                    ;Popup that is open

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.Close
; Purpose:    Hide the popup.
; Arguments:  None.
; Return:     Nothing.

Method NeoPopup.Close, uses xsi
  SetObject xsi
  .if [xsi].dOpen != FALSE
    m2z [xsi].dOpen
    .if hNeoPopupHook != 0
      invoke UnhookWindowsHookEx, hNeoPopupHook
      m2z hNeoPopupHook
    .endif
    m2z pNeoPopupOpen
    .if [xsi].hWnd != 0
      invoke ShowWindow, [xsi].hWnd, SW_HIDE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.Done
; Purpose:    Finalize the NeoPopup object.
; Arguments:  None.
; Return:     Nothing.

Method NeoPopup.Done, uses xsi
  SetObject xsi
  OCall xsi.Close
  .if [xsi].hWnd != 0
    invoke DestroyWindow, [xsi].hWnd                    ;OnNcDestroy resets hWnd
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.HookProc
; Purpose:    Mouse hook, active while the popup is open. pSelf is the hook code.
; Arguments:  Arg1: Mouse message.
;             Arg2: -> MOUSEHOOKSTRUCT.
; Return:     xax = Result of the next hook.

Method NeoPopup.HookProc, uses xbx xdi, wParam:WPARAM, lParam:LPARAM
  mov xbx, pNeoPopupOpen
  .if SDWORD ptr pSelf == HC_ACTION && xbx != NULL
    mov eax, DWORD ptr wParam
    .if eax == WM_LBUTTONDOWN || eax == WM_RBUTTONDOWN || eax == WM_MBUTTONDOWN || \
        eax == WM_NCLBUTTONDOWN || eax == WM_NCRBUTTONDOWN || eax == WM_NCMBUTTONDOWN
      mov xax, lParam
      mov xdi, [xax].MOUSEHOOKSTRUCT.hwnd
      .if xdi != [xbx].$Obj(NeoPopup).hWnd && xdi != [xbx].$Obj(NeoPopup).hHost
        invoke IsChild, [xbx].$Obj(NeoPopup).hWnd, xdi
        .if eax == FALSE
          invoke SendMessage, [xbx].$Obj(NeoPopup).hHost, WM_NEO_POPUPEND, 0, 0
        .endif
      .endif
    .endif
  .endif
  invoke CallNextHookEx, 0, SDWORD ptr pSelf, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.Init
; Purpose:    Create the hidden window.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window HANDLE of the host.
; Return:     Nothing.

Method NeoPopup.Init, uses xsi, pOwner:POINTER, hHostWnd:HWND
  SetObject xsi
  m2m [xsi].hHost, hHostWnd, xax
  invoke CreateWindowEx, WS_EX_TOPMOST or WS_EX_TOOLWINDOW or WS_EX_NOACTIVATE, \
                         offset szNeoPopupClass, NULL, WS_POPUP or WS_CLIPCHILDREN, \
                         0, 0, 0, 0, hHostWnd, 0, hInstance, pSelf
  ACall xsi.Init, pOwner, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.Layout
; Purpose:    Place the content.
; Arguments:  None.
; Return:     Nothing.

Method NeoPopup.Layout, uses xbx xsi
  local CRect:RECT

  SetObject xsi
  .if [xsi].hContent != 0
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mov ebx, $32($OCall(xsi.Scale, NEO_POPUP_RING))
    GrowRect CRect, ebx
    mov eax, CRect.left
    sub CRect.right, eax
    mov eax, CRect.top
    sub CRect.bottom, eax
    invoke SetWindowPos, [xsi].hContent, NULL, CRect.left, CRect.top, CRect.right, CRect.bottom, \
                         SWP_NOZORDER or SWP_NOACTIVATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. Forward it to the host.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPopup.OnCommand,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hHost
  invoke SendMessage, xax, WM_COMMAND, wParam, lParam   ;It can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.OnMouseActivate
; Purpose:    Event procedure for WM_MOUSEACTIVATE message. The host keeps the focus.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MA_NOACTIVATE.

Method NeoPopup.OnMouseActivate,, wParam:WPARAM, lParam:LPARAM
  mov eax, MA_NOACTIVATE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.OnNcDestroy
; Purpose:    Event procedure for WM_NCDESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPopup.OnNcDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
  m2z [xsi].hWnd
  OCall xsi.Close
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.Open
; Purpose:    Show the popup below an area, or above it if there is more space.
; Arguments:  Arg1: -> RECT of the area, screen coordinates.
;             Arg2: Width in pixels.
;             Arg3: Height in pixels. It is reduced if the monitor is too small.
; Return:     Nothing.

Method NeoPopup.Open, uses xbx xdi xsi, pArea:PRECT, dWidth:DWORD, dHeight:DWORD
  local MonInfo:MONITORINFO, sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  mov xbx, pArea
  .if pNeoPopupOpen != NULL && pNeoPopupOpen != xsi
    mov xax, pNeoPopupOpen
    invoke SendMessage, [xax].$Obj(NeoPopup).hHost, WM_NEO_POPUPEND, 0, 0
  .endif

  invoke MonitorFromRect, xbx, MONITOR_DEFAULTTONEAREST
  mov MonInfo.cbSize, sizeof(MONITORINFO)
  mov xdi, xax
  invoke GetMonitorInfo, xdi, addr MonInfo
  ;Space below and above
  mov ecx, MonInfo.rcWork.bottom
  sub ecx, [xbx].RECT.bottom
  mov edx, [xbx].RECT.top
  sub edx, MonInfo.rcWork.top
  mov eax, dHeight
  .if SDWORD ptr eax <= ecx || SDWORD ptr ecx >= edx
    sMin eax, ecx, eax
    m2m sdY, [xbx].RECT.bottom, ecx
  .else
    sMin eax, edx, eax
    mov ecx, [xbx].RECT.top
    sub ecx, eax
    mov sdY, ecx
  .endif
  mov dHeight, eax
  mov eax, MonInfo.rcWork.right
  sub eax, dWidth
  sMin eax, [xbx].RECT.left, eax
  sMax eax, MonInfo.rcWork.left, eax
  mov sdX, eax

  invoke SetWindowPos, [xsi].hWnd, HWND_TOPMOST, sdX, sdY, 0, 0, \
                       SWP_NOSIZE or SWP_NOACTIVATE     ;The DPI can change here
  invoke SetWindowPos, [xsi].hWnd, NULL, sdX, sdY, dWidth, dHeight, \
                       SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
  mov [xsi].dOpen, TRUE
  mov pNeoPopupOpen, xsi
  .if hNeoPopupHook == 0
    invoke GetCurrentThreadId
    mov ebx, eax
    mov hNeoPopupHook, $invoke(SetWindowsHookEx, WH_MOUSE, $MethodAddr(NeoPopup.HookProc), 0, ebx)
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPopup.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoPopup.Startup
  local WC:WNDCLASSEX

  invoke MemZero, addr WC, sizeof(WNDCLASSEX)
  mov WC.cbSize, sizeof(WNDCLASSEX)
  mov WC.style, CS_DROPSHADOW or CS_SAVEBITS
  mov xax, $MethodAddr(NeoPopup.WndProc)
  mov WC.lpfnWndProc, xax
  m2m WC.hInstance, hInstance, xax
  c2m WC.lpszClassName, offset szNeoPopupClass, xax
  mov WC.hCursor, $invoke(LoadCursor, 0, IDC_ARROW)
  invoke RegisterClassEx, addr WC
MethodEnd


endif
