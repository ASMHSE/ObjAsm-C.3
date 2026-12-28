; ==================================================================================================
; Title:      NeoApp.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoApp objects: application with one NeoWindow.
; Notes:      Version C.1.0, December 2026
;               - Initial release. The message loop is the one of SdiApp.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     NeoApp
; Purpose:    Implement the main window and the message loop of an application.
; Notes:      - Init of the descendant creates the window, see the NeoUX demo.
;             - hActiveMlsDlg: set it to hWnd to get Tab, Enter and the access keys (IsDialogMessage).

Object NeoApp, NeoAppID, NeoWindow
  RedefineMethod    Init
  VirtualMethod     OnIdle,         XWORD
  VirtualMethod     Run

  VirtualEvent      OnNcDestroy,    WM_NCDESTROY

  DefineVariable    hActiveMlsDlg,  HWND,       0       ;Active modeless dialog, can be only one
  DefineVariable    hAccelerators,  HACCEL,     0
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoApp.Init
; Purpose:    Initialize the NeoApp object.
; Arguments:  None.
; Return:     Nothing.

Method NeoApp.Init
  SetObject xcx
  ACall xcx.Init, NULL, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoApp.OnIdle
; Purpose:    Procedure called when the application is idle.
; Arguments:  Arg1: Number of times OnIdle was called since the last processed message.
; Return:     eax = Zero to stop getting more OnIdle calls.

Method NeoApp.OnIdle,, xCount:XWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoApp.OnNcDestroy
; Purpose:    Event procedure for WM_NCDESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoApp.OnNcDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SetWindowLongPtr, [xsi].hWnd, GWLP_USERDATA, NULL
  invoke PostQuitMessage, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoApp.Run
; Purpose:    Message loop.
; Arguments:  None.
; Return:     xax = Exit code passed to PostQuitMessage, -1 if there is no window.
; Note:       xdi = Idle counter.

Method NeoApp.Run, uses xbx xdi xsi
  local Msg:MSG

  SetObject xsi
  lea xbx, Msg
  xor edi, edi                                          ;Reset idle counter
  .if [xsi].hWnd != 0
    .repeat
      invoke PeekMessage, xbx, 0, 0, 0, PM_REMOVE
      .if eax == FALSE
        OCall xsi.OnIdle, xdi                           ;Pass idle count
        .if eax == 0
          invoke WaitMessage
        .else
          inc xdi
        .endif
      .else
        .break .if Msg.message == WM_QUIT
        .if [xsi].hActiveMlsDlg != 0
          .if $invoke(IsDialogMessage, [xsi].hActiveMlsDlg, xbx) != 0
            xor edi, edi                                ;Reset idle counter
            .continue
          .endif
        .endif
        .if $invoke(TranslateAccelerator, [xsi].hWnd, [xsi].hAccelerators, xbx) == 0
          invoke TranslateMessage, xbx
          invoke DispatchMessage, xbx
        .endif
        xor edi, edi                                    ;Reset idle counter
      .endif
    .until FALSE
    mov xax, Msg.wParam
  .else
    mov xax, -1
  .endif
MethodEnd

endif
