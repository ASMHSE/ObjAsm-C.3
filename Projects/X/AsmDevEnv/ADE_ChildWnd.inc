; ==================================================================================================
; Title:      ADE_ChildWnd.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Child Window implementation.
; ==================================================================================================


; ==================================================================================================
;  ADE_ChildWnd implementation
; ==================================================================================================

.code
; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.Done
; Purpose:    Finalize the ChildWnd object.
; Arguments:  None.
; Return:     Nothing.

Method ChildWnd.Done, uses xsi
  SetObject xsi
  mov xax, [xsi].pOwner
  dec [xax].$Obj(ClientWnd).dChildCount
  invoke StrDispose, [xsi].pFullFileName
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.Init
; Purpose:    Initialize the ChildWnd object.
; Arguments:  Arg1: -> Owner object.
; Return:     Nothing.

Method ChildWnd.Init,, pOwner:POINTER
  SetObject xcx
  mov xax, pOwner                                       ;xax -> ClientWnd
  inc [xax].$Obj(ClientWnd).dChildCount
  ACall xcx.Init, pOwner, NULL                          ;hWnd is set in WndProc
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnMdiActivate
; Purpose:    Event procedure for WM_MDIACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChildWnd.OnMdiActivate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke AppFrameThemeRequest                           ;Maximized child => its theme on the frame
  ;Manage Menu, Statusbar and Toolbar options
  mov xax, lParam
  .if xax == [xsi].hWnd
    mov xax, [xsi].pNcTheme                             ;E.g. error frame of the output pane
    .if xax == NULL
      lea xax, NcMdiChildTheme
    .endif
    invoke AdeNcTheme, xax                              ;High contrast: NULL (ADE_Contrast.inc)
    OCall xsi.SetNCTheme, xax
    invoke GetObjectID, xsi
    mov xcx, [xsi].pOwner
    OCall [xcx].$Obj(ClientWnd).pOwner::Application.ManageGuiCmds, [xsi].hWnd
    OCall xsi.ManageEditCmds
    OCall xsi.UpdateStatusbar
  .elseif xax == NULL                                   ;Last Child!
    mov xcx, [xsi].pOwner
    OCall [xcx].$Obj(ClientWnd).pOwner::Application.ManageGuiCmds, 0
    ;No document => clear the document information on the status bar
    mov xcx, [xsi].pOwner
    mov xcx, [xcx].$Obj(ClientWnd).pOwner                 ;xcx -> Application
    OCall [xcx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 1, NULL, SBT_SUNKEN
    mov xcx, [xsi].pOwner
    mov xcx, [xcx].$Obj(ClientWnd).pOwner                 ;xcx -> Application
    OCall [xcx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 2, NULL, SBT_SUNKEN
    mov xcx, [xsi].pOwner
    mov xcx, [xcx].$Obj(ClientWnd).pOwner                 ;xcx -> Application
    OCall [xcx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 3, NULL, SBT_SUNKEN
    mov xcx, [xsi].pOwner
    mov xcx, [xcx].$Obj(ClientWnd).pOwner                 ;xcx -> Application
    OCall [xcx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 4, NULL, SBT_SUNKEN
    mov xcx, [xsi].pOwner
    mov xcx, [xcx].$Obj(ClientWnd).pOwner                 ;xcx -> Application
    OCall [xcx].$Obj(Application).SBar::AdeStatusbar.SetPartText, 5, NULL, SBT_SUNKEN
  .endif
  ACall xsi.OnMdiActivate, wParam, lParam
  invoke DocTabsSync
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnNcCalcSize
; Purpose:    Event procedure for WM_NCCALCSIZE message. A minimized window has no client area.
;             Otherwise Windows paints its icon there, below the caption.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result of the default processing.

Method ChildWnd.OnNcCalcSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnNcCalcSize, wParam, lParam
  mov xbx, xax                                          ;Keep the result
  invoke IsIconic, [xsi].hWnd
  .if eax != FALSE
    mov xcx, lParam                                     ;The first member is always the client RECT
    m2m [xcx].RECT.top, [xcx].RECT.bottom, eax
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnSysCommand
; Purpose:    Event procedure for WM_SYSCOMMAND message. The minimize button of a minimized window
;             restores it.
; Arguments:  Arg1: First message parameter, SC_xxx.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method ChildWnd.OnSysCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  and eax, 0FFF0h
  .if eax == SC_MINIMIZE
    invoke IsIconic, [xsi].hWnd
    .if eax != FALSE
      mov wParam, SC_RESTORE
    .endif
  .endif
  OCall xsi.DefProc, WM_SYSCOMMAND, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.OnWindowPosChanged
; Purpose:    Event procedure for WM_WINDOWPOSCHANGED message. A minimized window can lie behind the
;             scrollbar of the MDI client, see CwPlaceIcons. A maximized window needs its buttons, see
;             MdiButtonsPlace.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter (-> WINDOWPOS).
; Return:     eax = Result of the default processing.

Method ChildWnd.OnWindowPosChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnWindowPosChanged, wParam, lParam
  mov xbx, xax                                          ;Keep the result
  invoke IsIconic, [xsi].hWnd
  .if eax != FALSE
    invoke AppFrameThemeRequest
  .else
    invoke IsZoomed, [xsi].hWnd
    .if eax != $ObjTmpl(Application).dMdiButtons
      invoke AppFrameThemeRequest
    .endif
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     ChildWnd.UpdateNC
; Purpose:    Repaint the frame. Window.UpdateNC paints nothing if the window is minimized, but an MDI
;             child is still visible then: its caption stays at the lower edge of the MDI client.
; Arguments:  None.
; Return:     Nothing.

Method ChildWnd.UpdateNC, uses xbx xsi
  SetObject xsi
  invoke IsIconic, [xsi].hWnd
  .if eax == FALSE
    ACall xsi.UpdateNC
  .elseif [xsi].pNCTheme != NULL
    mov xbx, $invoke(GetWindowDC, [xsi].hWnd)
    .if xbx != NULL
      OCall xsi.PaintNC, xbx
      invoke ReleaseDC, [xsi].hWnd, xbx
    .endif
  .endif
MethodEnd
