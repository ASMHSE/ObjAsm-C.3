; ==================================================================================================
; Title:      NeoLabel.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoLabel objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoLabelClass, "OAC_NeoLabel"
else
  externdef szNeoLabelClass:CHR                             ;Defined in the object library
endif

DEF_NEOLABEL          textequ <DEF_NEOCONTROL>


; --------------------------------------------------------------------------------------------------
; Object:     NeoLabel
; Purpose:    Implement a text, e.g. the name of an input field.
; Notes:      - Create it just before the control that it names: its access key (&) moves the focus to
;               the next control, and screen readers use it as the name of a NeoEdit.
;             - Styles: SS_LEFT, SS_CENTER, SS_RIGHT, SS_NOPREFIX. A long text is wrapped. With
;               SS_CENTERIMAGE it is one line in the middle of the height.
;             - Dialog resource: CONTROL "&Name:", ID, "OAC_NeoLabel", SS_LEFT, x, y, w, h

Object NeoLabel, NeoLabelID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  RedefineMethod    OnNcHitTest,    WPARAM, LPARAM

  RedefineVariable  pClassName,     offset szNeoLabelClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoLabel.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  SetObject xcx
  mov xbx, pInfo
  ACall xcx.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_TextControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.GetIdealSize
; Purpose:    Return the size of the text in one line.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoLabel.GetIdealSize,, pSize:PPOINT
  SetObject xcx
  OCall xcx.GetLabelSize, pSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_STATIC.

Method NeoLabel.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_STATIC
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message. The mouse goes through to the parent.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = HTTRANSPARENT.

Method NeoLabel.OnNcHitTest,, wParam:WPARAM, lParam:LPARAM
  mov xax, HTTRANSPARENT
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.Paint
; Purpose:    Paint the text.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoLabel.Paint, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov ebx, [xsi].dStyle
  and ebx, SS_CENTER or SS_RIGHT                        ;Same values as DT_CENTER and DT_RIGHT
  .ifBitSet [xsi].dStyle, SS_CENTERIMAGE
    or ebx, DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS
  .else
    or ebx, DT_WORDBREAK
  .endif
  .ifBitSet [xsi].dStyle, SS_NOPREFIX
    or ebx, DT_NOPREFIX
  .endif
  mov eax, NTC_WINDOWTEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_TEXT_DISABLED
  .endif
  OCall xsi.GetColor, eax
  OCall xsi.DrawLabel, pRect, eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.PartAt
; Purpose:    A label has no part that can be pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = NEO_PART_NONE.

Method NeoLabel.PartAt,, sdX:SDWORD, sdY:SDWORD
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoLabel.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoLabelClass, $MethodAddr(NeoLabel.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoLabel.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoLabel.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoLabelID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
