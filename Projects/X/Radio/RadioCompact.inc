; ==================================================================================================
; Title:      RadioCompact.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object, fifth part: compact view, volume with wheel and keys, always on top.
; Notes:      - The compact view shows only the menu bar and the display. It has the position and the
;               width of the full view, only the height is different, see LayoutFold. The other controls
;               stay as they are below the end of the window, so filter, selection and new stations are
;               not lost.
;             - In the compact view the keyboard belongs to PreMessage. No key and no access key gets to
;               the controls that are not visible. The button for mute is part of the display, Tab sets
;               the focus on it.
;             - Commands that need the lists show the full view first, see OnCommand.
; ==================================================================================================


VOLUME_STEP       equ   5                               ;Percent
NOTE_TIME         equ   1500                            ;Milliseconds
KEY_REPEATED      equ   40000000h                       ;lParam of WM_KEYDOWN

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.SetCompact
; Purpose:    Switch between compact and full view.
; Arguments:  Arg1: TRUE = compact.
; Return:     Nothing.

Method Application.SetCompact, uses xbx xsi, dOn:DWORD
  SetObject xsi
  mov eax, dOn
  .if eax != [xsi].dCompact
    mov ebx, $32($invoke(IsZoomed, [xsi].hWnd))
    .if eax != FALSE
      invoke ShowWindow, [xsi].hWnd, SW_RESTORE         ;The compact view is never maximized
      mov [xsi].dMaxView, ebx                           ;  but the full view will be again
    .endif
    mov eax, dOn
    mov [xsi].dCompact, eax
    mov [xsi].Display.dCompact, eax
    m2z [xsi].Display.dFocus
    m2z [xsi].Display.dHot                              ;The buttons are different
    OCall xsi.SetMaxBox
    mov [xsi].dSwitch, 1
    .if [xsi].dFitLater != FALSE                        ;The DPI has changed while it was maximized
      inc [xsi].dSwitch
    .endif
    mov [xsi].dFitLater, TRUE                           ;Layout must set the size
    OCall xsi.Layout
    m2z [xsi].dSwitch
    .if [xsi].dCompact == FALSE && [xsi].dMaxView != FALSE
      invoke ShowWindow, [xsi].hWnd, SW_SHOWMAXIMIZED
    .endif
    invoke InvalidateRect, [xsi].Display.hWnd, NULL, FALSE
    OCall xsi.FocusView
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FocusView
; Purpose:    Set the keyboard focus to the main control of the view.
; Arguments:  None.
; Return:     Nothing.

Method Application.FocusView, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].hList
  .if [xsi].dCompact != FALSE
    mov xbx, [xsi].Display.hWnd
  .elseif [xsi].pChoice != NULL
    mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_FOUND)
  .elseif [xsi].dResults != FALSE
    mov xbx, [xsi].hResults
  .endif
  invoke SetFocus, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetOnTop
; Purpose:    Keep the window in front of all others, or not. Its dialogs follow.
; Arguments:  Arg1: TRUE = on.
; Return:     Nothing.

Method Application.SetOnTop, uses xbx xsi, dOn:DWORD
  SetObject xsi
  m2m [xsi].dOnTop, dOn, eax
  mov xbx, HWND_NOTOPMOST
  .if eax != FALSE
    mov xbx, HWND_TOPMOST
  .endif
  invoke SetWindowPos, [xsi].hWnd, xbx, 0, 0, 0, 0, SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
  .if [xsi].dOnTop != FALSE
    invoke GetWindowLongPtr, [xsi].hWnd, GWL_EXSTYLE
    .if !(eax & WS_EX_TOPMOST)                          ;Windows ignores the first try of a program in the
      invoke SetWindowPos, [xsi].hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, \
                           SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE
      invoke SetWindowPos, [xsi].hWnd, xbx, 0, 0, 0, 0, \
                           SWP_NOMOVE or SWP_NOSIZE or SWP_NOACTIVATE  ;  background, for example at logon
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.StepVolume
; Purpose:    Change the volume and show it for a short time.
; Arguments:  Arg1: Number of steps, negative = down.
; Return:     Nothing.

Method Application.StepVolume, uses xbx xsi, sdSteps:SDWORD
  local cText[64]:CHR

  SetObject xsi
  OCall xsi.GetVolume
  .if eax == -1
    .if [xsi].Cast.dFixed != FALSE
      OCall xsi.ShowNote, $OfsCStr("The volume of this TV cannot be changed")
    .else
      OCall xsi.ShowNote, $OfsCStr("The volume of the TV is not known yet")
    .endif
    ExitMethod
  .endif
  mov ebx, sdSteps
  imul ebx, ebx, VOLUME_STEP
  add ebx, eax
  .if SDWORD ptr ebx < 0
    xor ebx, ebx
  .elseif SDWORD ptr ebx > 100
    mov ebx, 100
  .endif
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_VOLUME, TBM_SETPOS, TRUE, xbx
  OCall xsi.SetVolume, ebx
  mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Volume %u%%"))
  invoke wsprintf, addr cText, pTrFormat, ebx
  OCall xsi.ShowNote, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowNote
; Purpose:    Show a text for a short time in place of the status.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method Application.ShowNote, uses xsi, pText:PSTRING
  SetObject xsi
  m2z [xsi].dWarnNote
  OCall [xsi].Display::RadioDisplay.SetNote, pText
  invoke SetTimer, [xsi].hWnd, TIMER_NOTE, NOTE_TIME, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PreMessage
; Purpose:    Handle keys and the mouse wheel before the dialog manager gets them.
; Arguments:  Arg1: -> MSG.
; Return:     eax = TRUE if the message is done.

Method Application.PreMessage, uses xbx xdi xsi, pMsg:POINTER
  local Rct:RECT, Pnt:POINT

  SetObject xsi
  mov xbx, pMsg
  mov edi, [xbx].MSG.message
  .if edi != WM_MOUSEWHEEL && (edi < WM_KEYFIRST || edi > WM_KEYLAST)
    xor eax, eax
    ExitMethod
  .endif
  mov xax, [xbx].MSG.hwnd
  .if xax != [xsi].hWnd
    invoke IsChild, [xsi].hWnd, [xbx].MSG.hwnd
    .if eax == FALSE
      ExitMethod
    .endif
  .endif

  .if edi == WM_MOUSEWHEEL
    mov eax, DWORD ptr [xbx].MSG.lParam
    movsx ecx, ax
    sar eax, 16
    mov Pnt.x, ecx
    mov Pnt.y, eax
    invoke GetWindowRect, [xsi].Display.hWnd, addr Rct
    mov eax, Pnt.x
    mov ecx, Pnt.y
    .if SDWORD ptr eax < Rct.left || SDWORD ptr eax >= Rct.right || \
        SDWORD ptr ecx < Rct.top || SDWORD ptr ecx >= Rct.bottom
      m2z [xsi].sdWheel
      xor eax, eax                                      ;The list scrolls
      ExitMethod
    .endif
    mov eax, DWORD ptr [xbx].MSG.wParam
    sar eax, 16
    add eax, [xsi].sdWheel                              ;Touchpads send small parts of a step
    cdq
    mov ecx, WHEEL_DELTA
    idiv ecx
    mov [xsi].sdWheel, edx
    .if eax != 0
      OCall xsi.StepVolume, eax
    .endif
    mov eax, TRUE
    ExitMethod
  .endif

  .if edi == WM_KEYDOWN
    mov xax, [xbx].MSG.wParam
    .if eax == VK_F11
      .if !(DWORD ptr [xbx].MSG.lParam & KEY_REPEATED)
        invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_COMPACT, 0
      .endif
      mov eax, TRUE
      ExitMethod
    .elseif eax == VK_F9
      .if !(DWORD ptr [xbx].MSG.lParam & KEY_REPEATED)
        invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_TOUCH, 0
      .endif
      mov eax, TRUE
      ExitMethod
    .elseif eax == VK_ESCAPE && (DWORD ptr [xbx].MSG.lParam & KEY_REPEATED)
      mov eax, TRUE                                     ;The first one opened the full view, a held
      ExitMethod                                        ;  key must not close the program
    .elseif eax == "M"
      invoke GetKeyState, VK_CONTROL
      .if eax & 8000h
        invoke GetKeyState, VK_MENU                     ;AltGr is Ctrl and Alt
        .if !(eax & 8000h)
          .if !(DWORD ptr [xbx].MSG.lParam & KEY_REPEATED)
            invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDC_BTN_MUTE, 0
          .endif
          mov eax, TRUE
          ExitMethod
        .endif
      .endif
    .elseif eax == "T"
      invoke GetKeyState, VK_CONTROL
      .if eax & 8000h
        invoke GetKeyState, VK_MENU                     ;AltGr is Ctrl and Alt
        .if !(eax & 8000h) && !(DWORD ptr [xbx].MSG.lParam & KEY_REPEATED)
          invoke PostMessage, [xsi].hWnd, WM_COMMAND, IDM_TIMER, 0
          mov eax, TRUE
          ExitMethod
        .endif
      .endif
    .elseif eax == VK_UP || eax == VK_DOWN
      invoke GetKeyState, VK_CONTROL
      .if eax & 8000h
        invoke GetFocus
        .if xax != [xsi].hResults || [xsi].dCompact != FALSE  ;This list uses Ctrl for its selection
          mov edi, 1
          mov xax, [xbx].MSG.wParam
          .if eax == VK_DOWN
            neg edi
          .endif
          OCall xsi.StepVolume, edi
          mov eax, TRUE
          ExitMethod
        .endif
      .endif
    .endif
  .endif
  .if [xsi].dCompact == FALSE
    xor eax, eax
    ExitMethod
  .endif

  ;Compact view
  .if edi == WM_KEYDOWN
    .if !(DWORD ptr [xbx].MSG.lParam & KEY_REPEATED)
      mov xax, [xbx].MSG.wParam
      .if eax == VK_SPACE || eax == VK_RETURN
        mov ecx, IDC_BTN_PLAY
        .if [xsi].Display.dFocus != FALSE
          mov ecx, IDC_BTN_MUTE
        .endif
        mov edi, ecx
        invoke SendMessage, [xsi].hWnd, WM_COMMAND, xdi, 0
      .elseif eax == VK_TAB
        xor [xsi].Display.dFocus, TRUE
        invoke InvalidateRect, [xsi].Display.hWnd, NULL, FALSE
      .elseif eax == VK_ESCAPE
        OCall xsi.SetCompact, FALSE
      .endif
    .endif
  .elseif edi == WM_SYSKEYDOWN || edi == WM_SYSKEYUP || edi == WM_SYSCHAR || edi == WM_SYSDEADCHAR || \
          edi == WM_KEYUP                               ;Alt: menu bar and shortcuts
    invoke TranslateMessage, xbx
    invoke DispatchMessage, xbx
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Run
; Purpose:    Message loop, as in DlgApp, but PreMessage sees the messages first.
; Arguments:  None.
; Return:     xax = Exit code.

Method Application.Run, uses xbx xsi
  local Msg:MSG

  SetObject xsi
  lea xbx, Msg
  .if [xsi].hWnd == 0
    mov xax, -1
    ExitMethod
  .endif
  .if [xsi].dOnTop != FALSE                             ;Windows ignores it before the window is shown
    OCall xsi.SetOnTop, TRUE
  .endif
  .while TRUE
    invoke GetMessage, xbx, 0, 0, 0
    .break .if eax == 0 || eax == -1
    OCall xsi.ViewFocus
    OCall xsi.PreMessage, xbx
    .if eax == FALSE
      .if [xsi].hActiveMlsDlg != 0
        invoke IsDialogMessage, [xsi].hActiveMlsDlg, xbx
      .else
        invoke IsDialogMessage, [xsi].hWnd, xbx
      .endif
      .if eax == FALSE
        invoke TranslateMessage, xbx
        invoke DispatchMessage, xbx
      .endif
    .endif
    OCall xsi.TouchMark
  .endw
  mov xax, Msg.wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnCaptureChanged, OnLButtonDblClk, OnLButtonDown, OnLButtonUp, OnMouseLeave,
;             OnMouseMove
; Purpose:    Event procedures for the mouse over the display. The static control lets it through.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnCaptureChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Display::RadioDisplay.SetButton, [xsi].Display.dHot, FALSE
  xor eax, eax
MethodEnd

Method Application.OnLButtonDblClk, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  OCall [xsi].Display::RadioDisplay.OnButton, DWORD ptr lParam
  .if eax != FALSE
    OCall xsi.OnLButtonDown, wParam, lParam             ;Two fast clicks on a button
  .elseif [xsi].dDownBtn == RD_BTN_NONE                 ;Not the second click beside a button
    invoke GetClientRect, [xsi].Display.hWnd, addr Rct
    mov eax, DWORD ptr lParam
    shr eax, 16
    .if eax < Rct.bottom
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_COMPACT, 0
    .endif
  .endif
  xor eax, eax
MethodEnd

Method Application.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Display::RadioDisplay.OnButton, DWORD ptr lParam
  mov [xsi].dDownBtn, eax
  .if eax != RD_BTN_NONE
    invoke SetCapture, [xsi].hWnd
    OCall [xsi].Display::RadioDisplay.SetButton, [xsi].dDownBtn, [xsi].dDownBtn
  .endif
  xor eax, eax
MethodEnd

Method Application.OnLButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].Display.dDown != FALSE
    mov ebx, [xsi].Display.dHot
    .if ebx != [xsi].Display.dDown                      ;The mouse has left the button
      xor ebx, ebx
    .endif
    invoke ReleaseCapture
    .if ebx == RD_BTN_FOLD
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDM_COMPACT, 0
    .elseif ebx == RD_BTN_MUTE
      invoke SendMessage, [xsi].hWnd, WM_COMMAND, IDC_BTN_MUTE, 0
    .endif
    xor eax, eax
  .else
    ACall xsi.OnLButtonUp, wParam, lParam
  .endif
MethodEnd

Method Application.OnMouseLeave, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Display::RadioDisplay.SetButton, FALSE, [xsi].Display.dDown
  xor eax, eax
MethodEnd

Method Application.OnMouseMove, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Track:TRACKMOUSEEVENT

  SetObject xsi
  OCall [xsi].Display::RadioDisplay.OnButton, DWORD ptr lParam
  mov ebx, eax
  .if ebx != [xsi].Display.dHot
    OCall [xsi].Display::RadioDisplay.SetButton, ebx, [xsi].Display.dDown
    .if ebx != FALSE
      mov Track.cbSize, sizeof(Track)
      mov Track.dwFlags, TME_LEAVE
      m2m Track.hwndTrack, [xsi].hWnd, xax
      mov Track.dwHoverTime, 0
      invoke TrackMouseEvent, addr Track
    .endif
  .endif
  ACall xsi.OnMouseMove, wParam, lParam
MethodEnd
