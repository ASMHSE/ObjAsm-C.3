; ==================================================================================================
; Title:      ADE_Frame.inc
; Author:     G. Friedrich
; Version:    1.0.0
; Purpose:    ObjAsm Assembler Development Environment: main window with NeoUX.
; Notes:      Version 1.0.0, December 2026
;               - Initial release.
;             - AdeFrame is a NeoApp (NeoWindow with a message loop) that is the frame window of a MDI
;               application, like MdiApp.
;             - The menu bar is part of the caption. NeoMenu supports that only for a window without
;               a MDI client, so AppMenuInit tells it about the client window afterwards, and
;               AppMenuSet replaces WM_MDISETMENU. Windows itself doesn't know the menu, use AppMenuGet
;               instead of GetMenu.
; ==================================================================================================


AdeFrameID          equ   0

; --------------------------------------------------------------------------------------------------
; Object:     AdeFrame
; Purpose:    Frame window of a MDI application, painted by NeoWindow.

Object AdeFrame, AdeFrameID, NeoApp
  RedefineMethod    DefProc,        DWORD, WPARAM, LPARAM
  RedefineMethod    Run
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineMethod    OnSetFocus,     WPARAM, LPARAM

  DefineVariable    pClientWnd,     $ObjPtr(MdiClientWnd), NULL
  DefineVariable    pCommandLine,   PSTRING,    NULL
ObjectEnd

AdeMenuID           equ   0

; --------------------------------------------------------------------------------------------------
; Object:     AdeMenu
; Purpose:    NeoMenu for the menu bar in the caption of a MDI frame window. NeoMenu leaves the first popup
;             alone while a MDI child is maximized, because it is the system menu of the child in a menu
;             bar of Windows. A menu bar in the caption doesn't have it, and all its popups look like
;             the first one.

Object AdeMenu, AdeMenuID, NeoMenu
  VirtualMethod     AddWindows
  RedefineMethod    OnInitMenuPopup, WPARAM, LPARAM
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Method:     AdeFrame.DefProc
; Purpose:    Default processing of a window message.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.

Method AdeFrame.DefProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  local hClient:HWND

  SetObject xcx
  m2z hClient
  mov xax, [xcx].pClientWnd
  .if xax != NULL
    m2m hClient, [xax].$Obj(MdiClientWnd).hWnd, xdx
  .endif
  invoke DefFrameProc, [xcx].hWnd, hClient, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMenu.AddWindows
; Purpose:    Add a separator and the MDI windows to the Window menu. Windows does it only for a menu
;             that it knows (WM_MDISETMENU), and this one is in the caption. The commands are those of
;             Windows, DefFrameProc processes them.
; Arguments:  None.
; Return:     eax = Number of windows.

Method AdeMenu.AddWindows, uses xbx xdi xsi
  local hActive:HWND, dFlags:DWORD, dID:DWORD, cText[MAX_PATH + 8]:CHRW

  SetObject xsi
  mov hActive, $invoke(SendMessage, [xsi].hMdiClientWnd, WM_MDIGETACTIVE, 0, 0)
  xor ebx, ebx
  .while ebx < 10
    lea eax, [ebx + 50000]                              ;idFirstChild
    mov dID, eax
    mov xdi, $invoke(GetDlgItem, [xsi].hMdiClientWnd, dID)
    .break .if xax == 0
    .if ebx == 0
      invoke AppendMenuW, [xsi].hMdiWindowMenu, MF_SEPARATOR, 0, NULL
    .endif
    .if ebx == 9
      invoke AppendMenuW, [xsi].hMdiWindowMenu, MF_STRING, NEO_MENU_WINDOW_MORE, $OfsCStrW("...")
      .break
    .endif
    mov dFlags, MF_STRING
    .if xdi == hActive
      mov dFlags, MF_STRING or MF_CHECKED
    .endif
    lea eax, [ebx + "1"]
    mov DWORD ptr cText, "&"
    mov cText[2], ax
    mov DWORD ptr cText[4], " "
    invoke GetWindowTextW, xdi, addr cText[6], MAX_PATH
    invoke AppendMenuW, [xsi].hMdiWindowMenu, dFlags, dID, addr cText
    inc ebx
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeMenu.OnInitMenuPopup
; Purpose:    Event procedure for WM_INITMENUPOPUP message.
; Arguments:  Arg1: First message parameter, menu HANDLE.
;             Arg2: Second message parameter.
; Return:     xax = Result of the ancestor.

Method AdeMenu.OnInitMenuPopup, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if xax == [xsi].hMdiWindowMenu                       ;Rebuild the list of the windows
    OCall xsi.WindowMenuRemove, wParam
    OCall xsi.AddWindows
    .if eax != 0                                        ;Without the separator it changes all items
      OCall xsi.WindowMenuCreate, wParam
    .endif
    m2z [xsi].hMdiWindowMenu                            ;Done. The ancestor only has to convert it
    mov xbx, wParam
  .else
    mov xbx, [xsi].hMdiWindowMenu
  .endif
  mov xdi, [xsi].hMdiClientWnd
  m2z [xsi].hMdiClientWnd
  ACall xsi.OnInitMenuPopup, wParam, lParam
  mov [xsi].hMdiClientWnd, xdi
  mov [xsi].hMdiWindowMenu, xbx
  mov xbx, xax
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeFrame.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. DefFrameProc passes the focus to the active
;             MDI child.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method AdeFrame.OnSetFocus,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.DefProc, WM_SETFOCUS, wParam, lParam
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeFrame.Run
; Purpose:    Message loop.
; Arguments:  None.
; Return:     xax = Exit code passed to PostQuitMessage, -1 if there is no window.
; Note:       xdi = Idle counter.

Method AdeFrame.Run, uses xbx xdi xsi
  local Msg:MSG, dAltUsed:DWORD

  SetObject xsi
  mov dAltUsed, FALSE
  lea xbx, Msg
  xor edi, edi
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
            xor edi, edi
            .continue
          .endif
        .endif
        ;After a key like <ALT>+F9 the release of <ALT> must not activate the menu
        .if Msg.wParam == VK_MENU
          .if Msg.message == WM_SYSKEYUP || Msg.message == WM_KEYUP
            mov eax, dAltUsed
            mov dAltUsed, FALSE
            .if eax != FALSE
              xor edi, edi
              .continue
            .endif
          .endif
        .endif
        invoke GitPreTranslate, xbx                     ;ADE_GitHub.inc
        .if eax != FALSE
          xor edi, edi
          .continue
        .endif
        invoke TranslateAccelerator, [xsi].hWnd, [xsi].hAccelerators, xbx
        .if eax != 0 && Msg.message == WM_SYSKEYDOWN
          mov dAltUsed, TRUE
        .endif
        .if eax == 0
          mov xcx, [xsi].pClientWnd
          .if xcx != NULL
            invoke TranslateMDISysAccel, [xcx].$Obj(MdiClientWnd).hWnd, xbx
          .endif
          .if eax == 0 && Msg.message == WM_SYSCHAR && Msg.wParam != " "
            ;Alt+letter: Windows would search a menu bar of its own
            invoke GetAncestor, Msg.hwnd, GA_ROOT
            .if xax == [xsi].hWnd
              invoke SendMessage, xax, WM_SYSCOMMAND, SC_KEYMENU, Msg.wParam
              mov eax, TRUE
            .else
              xor eax, eax
            .endif
          .endif
          .if eax == 0
            invoke TranslateMessage, xbx
            invoke DispatchMessage, xbx
          .endif
        .endif
        xor edi, edi
      .endif
    .until FALSE
    mov xax, Msg.wParam
  .else
    mov xax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     AdeFrame.WndProc
; Purpose:    Window procedure. Like NeoWindow.WndProc, but with DefFrameProc.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result, depends on the message.
; Note:       The window HANDLE is passed in pSelf.

$PreLinesAdeFrame macro
  mov xax, [xsi].$Obj(AdeFrame).pClientWnd              ;;These lines expand before @@DefProc label
  .if xax != NULL
    mov xdx, [xax].$Obj(WinPrimer).hWnd
  .else
    xor edx, edx
  .endif
  exitm <DefFrameProc, pSelf, xdx>                      ;;These are the first 3 args of DefFrameProc
endm

Method AdeFrame.WndProc, uses xsi, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    mov xax, lParam
    mov xsi, [xax].CREATESTRUCT.lpCreateParams
    mrm [xsi].$Obj(AdeFrame).hWnd, pSelf, xcx
    invoke SetWindowLongPtr, xcx, GWLP_USERDATA, xsi
  .else
    invoke GetWindowLongPtr, pSelf, GWLP_USERDATA
    xor edx, edx                                        ;No MDI client yet
    test xax, xax
    jz @@DefProc                                        ;Goto handler defined in DispatchEvent
    mov xsi, xax
    .if [xsi].$Obj(AdeFrame).dAlertFlags & NCA_RUNNING
      ;A click into the window or one of its controls stops the blinking
      mov eax, uMsg
      mov xcx, wParam
      .if eax == WM_LBUTTONDOWN || eax == WM_NCLBUTTONDOWN || \
          (eax == WM_PARENTNOTIFY && cx == WM_LBUTTONDOWN)
        OCall xsi::AdeFrame.StopAlert
      .endif
    .endif
  .endif

  ;The $PreLinesAdeFrame() macro expands before the @@DefProc label!
  DispatchEvent <$PreLinesAdeFrame()>                   ;xsi -> Object Instance
MethodEnd
