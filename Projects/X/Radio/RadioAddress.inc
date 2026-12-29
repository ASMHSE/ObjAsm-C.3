; ==================================================================================================
; Title:      RadioAddress.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm dialog of Radio to type the address of a station.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     RadioAddress
; Purpose:    Modal dialog. Usage: New, Init, set pText, Show, read dResult, Done.

Object RadioAddress,, DialogModal
  RedefineMethod    CtlsSet
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, parent window
  RedefineMethod    OnCommand,      WPARAM, LPARAM

  DefineVariable    pText,          PSTRING,    NULL            ;-> Buffer for MAX_URL_CHARS characters
  DefineVariable    dResult,        DWORD,      FALSE           ;TRUE = play it
ObjectEnd


.const
AdrRows           dw    ROW_RIGHT, IDOK, IDCANCEL, 0, 0  ;See AppTrRow

.code
; --------------------------------------------------------------------------------------------------
; Method:     RadioAddress.CtlsSet
; Purpose:    Show the last address and center the dialog on its parent.
; Arguments:  None.
; Return:     Nothing.

Method RadioAddress.CtlsSet, uses xbx xdi xsi
  local Rct:RECT, PRect:RECT

  SetObject xsi
  invoke DlgTouch, [xsi].hWnd, DT_ADDRESS
  invoke AppTrDialog, [xsi].hWnd, offset AdrRows
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_ADR_TEXT, EM_LIMITTEXT, MAX_URL_CHARS - 1, 0
  invoke SetDlgItemText, [xsi].hWnd, IDC_ADR_TEXT, [xsi].pText
  invoke GetWindowRect, [xsi].hWnd, addr Rct
  invoke GetWindowRect, [xsi].hParent, addr PRect
  mov ebx, PRect.left
  add ebx, PRect.right
  sub ebx, Rct.right
  add ebx, Rct.left
  sar ebx, 1
  mov edi, PRect.top
  add edi, PRect.bottom
  sub edi, Rct.bottom
  add edi, Rct.top
  sar edi, 1
  invoke MoveWindowVisible, [xsi].hWnd, ebx, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAddress.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
; Return:     Nothing.

Method RadioAddress.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner, hParentWnd, IDD_DLG_ADDRESS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioAddress.OnCommand
; Purpose:    Event procedure for WM_COMMAND.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioAddress.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, wParam
  .if ax == IDOK
    invoke GetDlgItemText, [xsi].hWnd, IDC_ADR_TEXT, [xsi].pText, MAX_URL_CHARS
    invoke StrLRTrim, [xsi].pText, [xsi].pText
    mov xcx, [xsi].pText
    .if CHR ptr [xcx] == 0                              ;Nothing to play
      invoke GetDlgItem, [xsi].hWnd, IDC_ADR_TEXT
      invoke SetFocus, xax
    .else
      mov [xsi].dResult, TRUE
      OCall xsi.DestroyDialog, 0
    .endif
  .elseif ax == IDCANCEL
    OCall xsi.DestroyDialog, 0
  .endif
  xor eax, eax
MethodEnd
