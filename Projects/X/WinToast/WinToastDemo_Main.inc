; ==================================================================================================
; Title:      WinToastDemo_Main.inc
; Author:     G. Friedrich
; Version:    See WinToastDemo.asm
; Purpose:    ObjAsm WinToastDemo application object.
; ==================================================================================================


WM_TOAST_EVENT        equ   WM_APP + 1                  ;wParam = WTE_xxx, lParam -> WINTOAST_EVENT

TIMER_SHOW            equ   1                           ;Show the toast of the hidden program
TIMER_RESTORE         equ   2                           ;Show the window again if no event arrives
DELAY_SHOW            equ   2000                        ;ms
DELAY_RESTORE         equ   45000                       ;ms

TEXT_CHARS            equ   512
MSG_CHARS             equ   1025                        ;wsprintf writes up to 1024 characters

; --------------------------------------------------------------------------------------------------
; Object:     Application
; Purpose:    Dialog application that shows toasts and lists their events.

Object Application,, DlgApp
  RedefineMethod    Done
  RedefineMethod    Init

  VirtualEvent      OnCommand,      WM_COMMAND
  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnToastEvent,   WM_TOAST_EVENT

  StaticMethod      HideAndShow
  StaticMethod      Log,            PSTRINGW                    ;-> Text
  StaticMethod      LogResult,      PSTRINGW, DWORD             ;-> Action, HRESULT
  StaticMethod      Restore
  StaticMethod      ShowToast

  DefineVariable    dHidden,        DWORD,      FALSE
  DefineVariable    cImage,         CHRW,       MAX_PATH dup(0) ;Large image beside the exe file
  Embed             Toast,          WinToast
ObjectEnd


.code
; ==================================================================================================
;    Application implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  OCall [xsi].Toast::WinToast.RemoveAll                 ;A click on them would have no effect
  OCall [xsi].Toast::WinToast.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.HideAndShow
; Purpose:    Hide the window. The toast follows 2 seconds later.
; Arguments:  None.
; Return:     Nothing.

Method Application.HideAndShow, uses xsi
  SetObject xsi
  mov [xsi].dHidden, TRUE
  invoke ShowWindow, [xsi].hWnd, SW_HIDE
  invoke SetTimer, [xsi].hWnd, TIMER_SHOW, DELAY_SHOW, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the application.
; Arguments:  None.
; Return:     Nothing.

Method Application.Init, uses xbx xsi
  local pIcon:PSTRINGW, cIcon[MAX_PATH]:CHRW

  SetObject xsi
  ACall xsi.Init
  invoke CreateDialogParam, hInstance, IDD_DLG_MAIN, 0, $MethodAddr(DlgApp.WndProc), xsi
  invoke LoadIcon, hInstance, $OfsCStr("ICON_APP")
  mov xbx, xax
  invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_BIG, xbx
  invoke SendMessage, [xsi].hWnd, WM_SETICON, ICON_SMALL, xbx
  invoke SetDlgItemTextW, [xsi].hWnd, IDC_EDT_TITLE, $OfsCStrW("Hello from ObjAsm")
  invoke SetDlgItemTextW, [xsi].hWnd, IDC_EDT_TEXT, $OfsCStrW("This toast was shown by an assembler program.")

  ;The images are expected in the folder of the program: WinToastDemo.png and WinToastDemo_Image.png
  invoke GetModuleFileNameW, 0, addr cIcon, MAX_PATH
  invoke PathRemoveFileSpecW, addr cIcon
  invoke PathCombineW, addr [xsi].cImage, addr cIcon, $OfsCStrW("WinToastDemo_Image.png")
  invoke PathAppendW, addr cIcon, $OfsCStrW("WinToastDemo.png")
  m2z pIcon
  invoke PathFileExistsW, addr cIcon
  .if eax != FALSE
    lea xax, cIcon
    mov pIcon, xax
  .endif
  invoke PathFileExistsW, addr [xsi].cImage
  .if eax == FALSE
    mov [xsi].cImage, 0
  .endif

  OCall [xsi].Toast::WinToast.Init, xsi, [xsi].hWnd, WM_TOAST_EVENT, $OfsCStrW("ObjAsm.WinToastDemo"), \
                                    $OfsCStrW("ObjAsm Toast Demo"), pIcon
  OCall xsi.LogResult, $OfsCStrW("Init"), eax

  invoke ShowWindow, [xsi].hWnd, SW_SHOWNORMAL
  invoke UpdateWindow, [xsi].hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Log
; Purpose:    Append a line to the event list.
; Arguments:  Arg1: -> Text.
; Return:     Nothing.

Method Application.Log, uses xbx xsi, pText:PSTRINGW
  SetObject xsi
  invoke SendDlgItemMessageW, [xsi].hWnd, IDC_LST_LOG, LB_ADDSTRING, 0, pText
  mov ebx, eax
  invoke SendDlgItemMessageW, [xsi].hWnd, IDC_LST_LOG, LB_SETTOPINDEX, xbx, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LogResult
; Purpose:    Append the result of an action to the event list.
; Arguments:  Arg1: -> Name of the action.
;             Arg2: HRESULT.
; Return:     Nothing.

Method Application.LogResult, uses xsi, pAction:PSTRINGW, hResult:DWORD
  local cMsg[MSG_CHARS]:CHRW

  SetObject xsi
  .if hResult == S_OK
    invoke wsprintfW, addr cMsg, $OfsCStrW("%s: OK"), pAction
  .else
    invoke wsprintfW, addr cMsg, $OfsCStrW("%s: failed, HRESULT = %08Xh"), pAction, hResult
  .endif
  OCall xsi.Log, addr cMsg
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if handled, otherwise FALSE.

Method Application.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  mov ecx, eax
  shr ecx, 16
  .if ecx != BN_CLICKED
    xor eax, eax
    ExitMethod
  .endif
  movzx eax, ax
  .if eax == IDCANCEL
    invoke DestroyWindow, [xsi].hWnd
  .elseif eax == IDC_BTN_SHOW
    OCall xsi.ShowToast
  .elseif eax == IDC_BTN_HIDDEN
    OCall xsi.HideAndShow
  .elseif eax == IDC_BTN_REMOVE
    OCall [xsi].Toast::WinToast.Remove, [xsi].Toast.dToastID
    OCall xsi.LogResult, $OfsCStrW("Remove last"), eax
  .elseif eax == IDC_BTN_REMOVEALL
    OCall [xsi].Toast::WinToast.RemoveAll
    OCall xsi.LogResult, $OfsCStrW("Remove all"), eax
  .elseif eax == IDC_BTN_UNREGISTER
    OCall [xsi].Toast::WinToast.Unregister
    OCall xsi.LogResult, $OfsCStrW("Unregister (start the demo again to register)"), eax
  .else
    xor eax, eax
    ExitMethod
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnTimer
; Purpose:    Event procedure for WM_TIMER message.
; Arguments:  Arg1: First message parameter = timer ID.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method Application.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, wParam
  .if wParam == TIMER_SHOW
    OCall xsi.ShowToast
    .if eax == S_OK
      invoke SetTimer, [xsi].hWnd, TIMER_RESTORE, DELAY_RESTORE, NULL
    .else
      OCall xsi.Restore
    .endif
  .else
    OCall xsi.Restore
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnToastEvent
; Purpose:    Event procedure for the events of the toasts.
; Arguments:  Arg1: WTE_xxx.
;             Arg2: -> WINTOAST_EVENT. It must be freed here.
; Return:     eax = TRUE.

Method Application.OnToastEvent, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cMsg[MSG_CHARS]:CHRW

  SetObject xsi
  mov xdi, lParam
  .if wParam == WTE_ACTIVATED
    lea xbx, [xdi].WINTOAST_EVENT.cArgs
    invoke wsprintfW, addr cMsg, $OfsCStrW("Toast %u: activated, argument = %s"), \
                      [xdi].WINTOAST_EVENT.dToastID, xbx
  .elseif wParam == WTE_DISMISSED
    mov eax, [xdi].WINTOAST_EVENT.dCode
    .if eax == WTD_USER_CANCELED
      mov xbx, $OfsCStrW("closed by the user")
    .elseif eax == WTD_APP_HIDDEN
      mov xbx, $OfsCStrW("removed by the program")
    .else
      mov xbx, $OfsCStrW("timed out, now in the notification center")
    .endif
    invoke wsprintfW, addr cMsg, $OfsCStrW("Toast %u: %s"), [xdi].WINTOAST_EVENT.dToastID, xbx
  .else
    invoke wsprintfW, addr cMsg, $OfsCStrW("Toast %u: failed, HRESULT = %08Xh"), \
                      [xdi].WINTOAST_EVENT.dToastID, [xdi].WINTOAST_EVENT.dCode
  .endif
  OCall xsi.Log, addr cMsg
  MemFree xdi

  .if [xsi].dHidden != FALSE
    OCall xsi.Restore
  .elseif wParam == WTE_ACTIVATED
    .if $invoke(IsIconic, [xsi].hWnd)
      invoke ShowWindow, [xsi].hWnd, SW_RESTORE
    .endif
    invoke SetForegroundWindow, [xsi].hWnd
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Restore
; Purpose:    Show the hidden window again.
; Arguments:  None.
; Return:     Nothing.

Method Application.Restore, uses xsi
  SetObject xsi
  invoke KillTimer, [xsi].hWnd, TIMER_RESTORE
  .if [xsi].dHidden != FALSE
    mov [xsi].dHidden, FALSE
    invoke ShowWindow, [xsi].hWnd, SW_SHOW
    invoke SetForegroundWindow, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowToast
; Purpose:    Show a toast with the settings of the dialog.
; Arguments:  None.
; Return:     eax = HRESULT.

Method Application.ShowToast, uses xbx xsi
  local cTitle[TEXT_CHARS]:CHRW, cText[TEXT_CHARS]:CHRW, cMsg[64]:CHRW, hResult:DWORD

  SetObject xsi
  invoke GetDlgItemTextW, [xsi].hWnd, IDC_EDT_TITLE, addr cTitle, TEXT_CHARS
  invoke GetDlgItemTextW, [xsi].hWnd, IDC_EDT_TEXT, addr cText, TEXT_CHARS

  xor ebx, ebx
  .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_SILENT) == BST_CHECKED
    or ebx, WTF_SILENT
  .endif
  .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_LONG) == BST_CHECKED
    or ebx, WTF_LONG
  .endif
  mov [xsi].Toast.dFlags, ebx

  .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_BUTTONS) == BST_CHECKED
    OCall [xsi].Toast::WinToast.AddButton, $OfsCStrW("Yes"), $OfsCStrW("answer=yes"), WTB_APP
    OCall [xsi].Toast::WinToast.AddButton, $OfsCStrW("No"), $OfsCStrW("answer=no"), WTB_APP
    OCall [xsi].Toast::WinToast.AddButton, $OfsCStrW("GitHub"), \
                                           $OfsCStrW("https://github.com/ObjAsm"), WTB_LINK
  .endif
  .if [xsi].cImage != 0
    .if $invoke(IsDlgButtonChecked, [xsi].hWnd, IDC_CHK_IMAGE) == BST_CHECKED
      OCall [xsi].Toast::WinToast.SetImage, addr [xsi].cImage, WTI_INLINE
    .endif
  .endif

  OCall [xsi].Toast::WinToast.Show, addr cTitle, addr cText, $OfsCStrW("body")
  mov hResult, eax
  invoke wsprintfW, addr cMsg, $OfsCStrW("Toast %u: show"), [xsi].Toast.dToastID
  OCall xsi.LogResult, addr cMsg, hResult

  OCall [xsi].Toast::WinToast.GetSetting
  .if eax != WTS_ENABLED
    mov ebx, eax
    invoke wsprintfW, addr cMsg, $OfsCStrW("Notifications are turned off, setting = %i"), ebx
    OCall xsi.Log, addr cMsg
    mov hResult, E_FAIL
  .endif
  mov eax, hResult
MethodEnd
