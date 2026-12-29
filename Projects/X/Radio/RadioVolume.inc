; ==================================================================================================
; Title:      RadioVolume.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: minus and plus button beside the volume slider.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Pressing a button changes the volume by 1 % at once. A held button goes on after VOL_WAIT,
;               one step every VOL_REPEAT. It pauses while the mouse is beside the button.
;             - Every change goes the way of the slider: SetVolume for the PC or the TV, the sound comes
;               back if it was muted, Radio.ini is written when Radio closes.
;             - At 0 and 100 % the button only looks disabled. A disabled control would lose the keyboard
;               focus. SoundDraw in RadioMute.inc draws it.
; ==================================================================================================


VOL_WAIT          equ   400                             ;ms, so a click is always one step
VOL_REPEAT        equ   60                              ;ms, Windows makes about 16 steps per second of it
VOL_TIMER_WAIT    equ   5101h                           ;Timers of the button, not used by Windows
VOL_TIMER_REPEAT  equ   5102h

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.StepFine
; Purpose:    Change the volume with a button beside the slider.
; Arguments:  Arg1: Change in percent, negative = down.
; Return:     eax = TRUE if there may be another step, otherwise FALSE.

Method Application.StepFine, uses xbx xsi, sdChange:SDWORD
  SetObject xsi
  OCall xsi.GetVolume
  .if eax == -1
    OCall xsi.StepVolume, 0                             ;Tells why
    xor eax, eax
    ExitMethod
  .endif
  mov ebx, eax
  add ebx, sdChange
  .if SDWORD ptr ebx < 0 || SDWORD ptr ebx > 100
    xor eax, eax
    ExitMethod
  .endif
  mov [xsi].Cast.dFine, TRUE                            ;The TV may round it
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_VOLUME, TBM_SETPOS, TRUE, xbx
  OCall xsi.SetVolume, ebx
  mov [xsi].Cast.dFine, FALSE
  xor eax, eax
  .if ebx != 0 && ebx != 100
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  VolumeStop
; Purpose:    End the repetition.
; Arguments:  Arg1: Button HANDLE.
; Return:     Nothing.

VolumeStop proc hButton:HWND
  invoke KillTimer, hButton, VOL_TIMER_WAIT
  invoke KillTimer, hButton, VOL_TIMER_REPEAT
  ret
VolumeStop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  VolumeStep
; Purpose:    A button was pressed or is still held.
; Arguments:  Arg1: Button HANDLE.
;             Arg2: -> Application or NULL = button of a dialog.
;             Arg3: Change in percent.
; Return:     eax = TRUE if there may be another step, otherwise FALSE.

VolumeStep proc hButton:HWND, pApp:POINTER, xChange:UINT_PTR
  mov xcx, pApp
  .if xcx == NULL
    invoke DlgStep, hButton
  .else
    OCall xcx::Application.StepFine, SDWORD ptr xChange
  .endif
  ret
VolumeStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  VolumeProc
; Purpose:    Subclass procedure of both buttons and of those of the stop timer, see DlgMake.
; Arguments:  See SUBCLASSPROC. uID = 1 or -1 (change in percent), dData -> Application or NULL.
; Return:     xax = Depends on the message.

VolumeProc proc uses xbx hWnd:HWND, uMsg:UINT, wParam:WPARAM, lParam:LPARAM, uID:UINT_PTR, dData:DWORD_PTR
  mov xbx, dData
  .if uMsg == WM_NCDESTROY
    invoke VolumeStop, hWnd
    invoke RemoveWindowSubclass, hWnd, offset VolumeProc, uID

  .elseif dTouchDpi != 0 && uMsg == TP_QUERYSTATUS
    mov eax, TP_NO_GESTURES
    ret

  .elseif dTouchDpi != 0 && (uMsg == TP_POINTERDOWN || uMsg == TP_POINTERUPDATE || uMsg == TP_POINTERUP || \
          uMsg == TP_POINTERLOST)                       ;Finger or pen, see RadioTouch.inc
    invoke TouchHold, hWnd, uMsg, wParam, lParam
    .if eax != FALSE
      invoke VolumeStep, hWnd, xbx, uID
      .if eax != FALSE
        invoke SetTimer, hWnd, VOL_TIMER_WAIT, VOL_WAIT, NULL
      .endif
    .endif
    xor eax, eax
    ret

  .elseif uMsg == WM_LBUTTONDOWN || uMsg == WM_LBUTTONDBLCLK
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam  ;Sets focus, capture and the pressed state
    invoke VolumeStop, hWnd
    invoke VolumeStep, hWnd, xbx, uID
    .if eax != FALSE
      invoke SetTimer, hWnd, VOL_TIMER_WAIT, VOL_WAIT, NULL
    .endif
    xor eax, eax
    ret

  .elseif uMsg == WM_TIMER && (wParam == VOL_TIMER_WAIT || wParam == VOL_TIMER_REPEAT)
    invoke GetCapture
    .if xax == 0 && dTouchDpi != 0
      mov xax, hTouchHeld                               ;A finger holds it
    .endif
    .if xax != hWnd
      invoke VolumeStop, hWnd
    .else
      .if wParam == VOL_TIMER_WAIT
        invoke KillTimer, hWnd, VOL_TIMER_WAIT
        invoke SetTimer, hWnd, VOL_TIMER_REPEAT, VOL_REPEAT, NULL
      .endif
      invoke SendMessage, hWnd, BM_GETSTATE, 0, 0
      .if eax & BST_PUSHED                              ;The mouse is over the button
        invoke VolumeStep, hWnd, xbx, uID
        .if eax == FALSE
          invoke VolumeStop, hWnd
        .endif
      .endif
    .endif
    xor eax, eax
    ret

  .elseif uMsg == WM_LBUTTONUP || uMsg == WM_CAPTURECHANGED || uMsg == WM_CANCELMODE || uMsg == WM_KILLFOCUS
    invoke VolumeStop, hWnd

  .elseif uMsg == WM_GETDLGCODE                         ;Enter belongs to the button, not to the dialog
    invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
    .if wParam == VK_RETURN
      or eax, DLGC_WANTALLKEYS
    .endif
    ret

  .elseif (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP) && (wParam == VK_SPACE || wParam == VK_RETURN)
    invoke GetCapture
    .if xax != hWnd                                     ;Not while the mouse holds it
      .if uMsg == WM_KEYDOWN                            ;Windows repeats it while the key is held
        invoke SendMessage, hWnd, BM_SETSTATE, TRUE, 0
        invoke VolumeStep, hWnd, xbx, uID
      .else
        invoke SendMessage, hWnd, BM_SETSTATE, FALSE, 0
      .endif
    .endif
    xor eax, eax
    ret
  .endif
  invoke DefSubclassProc, hWnd, uMsg, wParam, lParam
  ret
VolumeProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  VolumeInit
; Purpose:    Prepare both buttons.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: -> Application.
; Return:     Nothing.

VolumeInit proc uses xbx hDlg:HWND, pApp:POINTER
  mov xbx, $invoke(GetDlgItem, hDlg, IDC_BTN_VOL_DOWN)
  invoke SetWindowSubclass, xbx, offset VolumeProc, -1, pApp
  mov xbx, $invoke(GetDlgItem, hDlg, IDC_BTN_VOL_UP)
  invoke SetWindowSubclass, xbx, offset VolumeProc, 1, pApp
  ret
VolumeInit endp
