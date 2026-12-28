; ==================================================================================================
; Title:      NeoRadioButton.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoRadioButton objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoRadioButtonClass, "OAC_NeoRadioButton"
else
  externdef szNeoRadioButtonClass:CHR                   ;Defined in the object library
endif


; --------------------------------------------------------------------------------------------------
; Object:     NeoRadioButton
; Purpose:    Implement a radio button.
; Notes:      - Styles, like the Windows radio button: BS_AUTORADIOBUTTON and BS_RADIOBUTTON.
;             - A group starts with a control that has WS_GROUP and ends before the next one. With
;               BS_AUTORADIOBUTTON, a click clears the other radio buttons of the group.
;             - Only the marked button of a group is a tab stop. The arrow keys move the mark.
;             - The parent gets WM_COMMAND with BN_CLICKED if the mark has changed.
;             - Dialog resource: CONTROL "&Text", ID, "OAC_NeoRadioButton",
;                                        BS_AUTORADIOBUTTON | WS_TABSTOP | WS_GROUP, x, y, w, h

Object NeoRadioButton, NeoRadioButtonID, NeoCheckBox
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    PaintMark,      PRECT
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM

  RedefineVariable  pClassName,     offset szNeoRadioButtonClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoRadioButton.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New value for NAX_SETVALUE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoRadioButton.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_SELECT
    OCall xsi.OnClick, 0, 0                             ;Last call, it can destroy the object
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRadioButton.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoRadioButton.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_RadioButtonControlTypeId
  mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_SELECT
  .ifBitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_ENABLED
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_FOCUSABLE  ;Only one of the group is a tab stop
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRadioButton.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoRadioButton.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_BUTTON or DLGC_RADIOBUTTON
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRadioButton.PaintMark
; Purpose:    Paint the circle with the dot.
; Arguments:  Arg1: -> RECT of the mark.
; Return:     Nothing.

Method NeoRadioButton.PaintMark, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dColor:COLORREF

  SetObject xsi
  mov xbx, pRect
  mov edi, [xbx].RECT.right
  sub edi, [xbx].RECT.left
  shr edi, 1                                            ;Radius
  OCall xsi.PaintMarkFace, xbx, edi, [xsi].dCheck
  mov dColor, eax
  .if [xsi].dCheck != BST_UNCHECKED
    CloneRect Rct, RECT ptr [xbx], xax
    OCall xsi.Scale, -5
    GrowRect Rct, eax
    OCall xsi.FillBox, addr Rct, edi, dColor
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRadioButton.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoRadioButton.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoRadioButtonClass, \
                                        $MethodAddr(NeoRadioButton.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRadioButton.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoRadioButton.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoRadioButtonID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
