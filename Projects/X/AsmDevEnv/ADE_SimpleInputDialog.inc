; ==================================================================================================
; Title:      ADE_SimpleInputDlg.inc
; Author:     G. Friedrich
; Version:    See ADE.asm
; Purpose:    ObjAsm Setup dialog implementation.
; ==================================================================================================


; ==================================================================================================
; SimpleInputDlg implementation
; ==================================================================================================

IDD_DLG_SIMPLEINPUT             equ 5000
IDC_STC_MESSAGE                 equ 1001
IDC_EDT_INPUT                   equ 1002
IDC_BTN_BACK                    equ 1003                ;Wizard steps (Application.WizardBox)
IDC_BTN_CANCEL                  equ 2
IDC_BTN_OK                      equ 1

.code
; --------------------------------------------------------------------------------------------------
; Method:     SimpleInputDialog.Done
; Purpose:    Finalize the SimpleInputDialog object, freeing allocated resources.
; Arguments:  None.
; Return:     Nothing.

Method SimpleInputDialog.Done, uses xsi
  SetObject xsi
  invoke StrDispose, [xsi].pMessage
  invoke StrDispose, [xsi].pCaption
  invoke StrDispose, [xsi].pResult
  invoke StrDispose, [xsi].pDefault
  invoke StrDispose, [xsi].pOkText
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleInputDialog.CtlsGet
; Purpose:    Get the controls of the dialog.
; Arguments:  None.
; Return:     Nothing.

Method SimpleInputDialog.CtlsGet, uses xbx xdi xsi
  local bBuffer[2048]:CHRA

  SetObject xsi
  invoke GetDlgItemTextA, [xsi].hWnd, IDC_EDT_INPUT, addr bBuffer, lengthof(bBuffer)
  mov [xsi].pResult, $invoke(StrNewA, addr bBuffer) 
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleInputDialog.CtlsSet
; Purpose:    Set the controls of the dialog.
; Arguments:  None.
; Return:     eax = This procedure should return TRUE to direct Windows to set the keyboard focus to
;                   the control specified by hwndFocus. Otherwise, it should return FALSE to prevent
;                   Windows from setting the default keyboard focus.

Method SimpleInputDialog.CtlsSet, uses xbx xdi xsi
  SetObject xsi
  invoke SetDlgItemTextA, [xsi].hWnd, IDC_STC_MESSAGE, [xsi].pMessage
  invoke SetWindowTextA, [xsi].hWnd, [xsi].pCaption
  .if [xsi].pDefault != NULL                            ;Preset text, selected
    invoke SetDlgItemTextA, [xsi].hWnd, IDC_EDT_INPUT, [xsi].pDefault
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_EDT_INPUT, EM_SETSEL, 0, -1
  .endif
  .if [xsi].pOkText != NULL                             ;E.g. "Next >" or "Create"
    invoke SetDlgItemTextA, [xsi].hWnd, IDC_BTN_OK, [xsi].pOkText
  .endif
  ;rc.exe adds WS_VISIBLE to every control, so the button has to be hidden here
  invoke GetDlgItem, [xsi].hWnd, IDC_BTN_BACK
  .if [xsi].dBack != FALSE
    invoke ShowWindow, xax, SW_SHOWNA
  .else
    invoke ShowWindow, xax, SW_HIDE
  .endif
  ;Dialog.OnInitDialog has focused the OK button: start in the edit control (text selected)
  invoke GetDlgItem, [xsi].hWnd, IDC_EDT_INPUT
  invoke SendMessage, [xsi].hWnd, WM_NEXTDLGCTL, xax, TRUE
  invoke AppTrDialog, [xsi].hWnd                        ;E.g. "Go to line"
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleInputDialog.Init
; Purpose:    Initialaize a SimpleInputDialog object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: -> Parent window HANDLE.
;             Arg3: -> Message string.
;             Arg4: -> Caption string.
; Return:     Nothing.

.data
align ALIGN_DATA
SimpleInputDialogChildrenInfo label DL_HEADER
DL_HEADER     {DLF_LOAD_MINMAX or DLF_LIMIT_MIN or DLF_LIMIT_MAX_Y} ;NeoGripper: see NdtFrameAttach
DL_CHILD_INFO {{000, 000, 100, 000}}      ;Edit
DL_CHILD_INFO {{000, 000, 100, 000}}      ;Label
DL_CHILD_INFO {{100, 000, 000, 000}}      ;OK Button
DL_CHILD_INFO {{100, 000, 000, 000}}      ;Cancel Button
DL_CHILD_INFO {{100, 000, 000, 000}}      ;Back Button

Method SimpleInputDialog.Init, uses xsi, pOwner:POINTER, hParent:HWND, pMessage:PSTRINGA, \
                                         pCaption:PSTRINGA
  SetObject xsi
  ACall xsi.Init, pOwner, hParent, IDD_DLG_SIMPLEINPUT
  c2m [xsi].pDynamicLayout, offset SimpleInputDialogChildrenInfo, xcx
  ;Own copies: Done frees them (the arguments may be Lua strings)
  mov [xsi].pMessage, $invoke(StrNewA, pMessage)
  mov [xsi].pCaption, $invoke(StrNewA, pCaption)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     SimpleInputDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. "< Back" (wizard steps) closes the dialog with
;             IDC_BTN_BACK and keeps the text, like OK.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero if handled.

Method SimpleInputDialog.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == IDC_BTN_BACK
    OCall xsi.CtlsGet
    OCall xsi.DestroyDialog, IDC_BTN_BACK
    xor eax, eax
  .else
    ACall xsi.OnCommand, wParam, lParam
  .endif
MethodEnd
