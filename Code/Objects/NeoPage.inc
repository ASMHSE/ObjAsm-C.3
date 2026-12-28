; ==================================================================================================
; Title:      NeoPage.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoPage objects: dialog template as a child window.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     NeoPage
; Purpose:    Implement a page: the controls of a dialog resource in a child window. It is a NeoDialog
;             without caption that is not modal, NeoPages uses it.
; Notes:      - InitRes creates it, hidden. The parent gives it a place with SetWindowPos.
;             - WM_COMMAND, WM_NOTIFY, WM_HSCROLL and WM_VSCROLL of the controls go to the parent. If that
;               is a NeoPages, they go on to the parent of that one, normally the dialog.
;             - Dialog units are converted like in the dialog around it.
;             - Use GetControl to get the object of a control.

Object NeoPage, NeoPageID, NeoDialog
  RedefineMethod    CreateWnd,      HWND, PSTRING
  RedefineMethod    Fit
  RedefineMethod    GetBaseUnits

  RedefineMethod    OnClose,        WPARAM, LPARAM
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  VirtualEvent      OnHScroll,      WM_HSCROLL
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnVScroll,      WM_VSCROLL
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.CreateWnd
; Purpose:    Create the hidden child window.
; Arguments:  Arg1: Parent window HANDLE.
;             Arg2: -> Title.
; Return:     xax = Window HANDLE.

Method NeoPage.CreateWnd,, hParentWnd:HWND, pTitle:PSTRING
  invoke CreateWindowEx, WS_EX_CONTROLPARENT, offset szNeoDialogClass, pTitle, \
                         WS_CHILD or WS_CLIPCHILDREN or WS_CLIPSIBLINGS, \
                         0, 0, 0, 0, hParentWnd, 0, hInstance, pSelf
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.Fit
; Purpose:    The parent sets the size. Arrange the controls.
; Arguments:  None.
; Return:     Nothing.

Method NeoPage.Fit
  SetObject xcx
  invoke SendMessage, [xcx].hWnd, WM_NEO_LAYOUT, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.GetBaseUnits
; Purpose:    Calculate the size of the dialog units. If the page is in a NeoDialog, both use the same
;             height, also in touch mode.
; Arguments:  None.
; Return:     Nothing.

Method NeoPage.GetBaseUnits, uses xbx xsi
  local cClass[32]:CHR

  SetObject xsi
  ACall xsi.GetBaseUnits
  mov xbx, [xsi].hWnd
  .while TRUE
    mov xbx, $invoke(GetAncestor, xbx, GA_PARENT)
    .break .if xbx == 0
    invoke GetClassName, xbx, addr cClass, lengthof cClass
    .break .if eax == 0
    invoke StrComp, addr cClass, offset szNeoDialogClass
    .if eax == 0
      invoke SendMessage, xbx, WM_GETOBJECTINSTANCE, 0, 0
      .if xax != NULL && [xax].$Obj(NeoDialog).sdResWidth != 0
        m2m [xsi].dBaseY, [xax].$Obj(NeoDialog).dBaseY, ecx
      .endif
      .break
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.OnClose
; Purpose:    Event procedure for WM_CLOSE message. A page is not closed.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoPage.OnClose,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPage.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_COMMAND, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.OnHScroll
; Purpose:    Event procedure for WM_HSCROLL message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPage.OnHScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_HSCROLL, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPage.OnNotify, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_NOTIFY, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoPage.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL message. The parent gets it.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent.

Method NeoPage.OnVScroll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetParent, [xsi].hWnd
  mov xcx, xax
  invoke SendMessage, xcx, WM_VSCROLL, wParam, lParam        ;Last call, it can destroy the object
MethodEnd

endif
