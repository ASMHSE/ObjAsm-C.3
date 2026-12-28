; ==================================================================================================
; Title:      NeoCheckBox.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoCheckBox objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoCheckBoxClass, "OAC_NeoCheckBox"
else
  externdef szNeoCheckBoxClass:CHR                      ;Defined in the object library
endif

NEO_CHECK_BOX         equ   18                          ;Size of the mark at 96 DPI
NEO_CHECK_GAP         equ   8                           ;Space between mark and text at 96 DPI
NEO_CHECK_RING        equ   3                           ;Space for the focus ring at 96 DPI


; --------------------------------------------------------------------------------------------------
; Object:     NeoCheckBox
; Purpose:    Implement a check box with 2 or 3 states.
; Notes:      - Styles, like the Windows check box: BS_AUTOCHECKBOX, BS_AUTO3STATE, BS_CHECKBOX and
;               BS_3STATE. The auto styles change the state with each click.
;             - The parent gets WM_COMMAND with BN_CLICKED after the change.
;             - Messages: BM_GETCHECK, BM_SETCHECK (BST_xxx) and those of NeoButton.
;             - PaintMark draws the mark. NeoRadioButton redefines it.
;             - Dialog resource: CONTROL "&Text", ID, "OAC_NeoCheckBox",
;                                        BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, h

Object NeoCheckBox, NeoCheckBoxID, NeoButton
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Paint,          PRECT
  VirtualMethod     PaintMark,      PRECT
  StaticMethod      PaintMarkFace,  PRECT, DWORD, DWORD
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnSetStyle,     WPARAM, LPARAM

  RedefineVariable  pClassName,     offset szNeoCheckBoxClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: New value for NAX_SETVALUE.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoCheckBox.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_TOGGLE
    OCall xsi.OnClick, 0, 0                             ;Last call, it can destroy the object
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoCheckBox.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_CheckBoxControlTypeId
  mov [xbx].NEO_ACCESS_INFO.dPatterns, NAP_TOGGLE
  m2m [xbx].NEO_ACCESS_INFO.sdValue, [xsi].dCheck, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.GetIdealSize
; Purpose:    Return the best size of the check box.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoCheckBox.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.GetLabelSize, xbx
  mov xcx, [xsi].pTheme
  mov eax, NEO_TARGET_MOUSE
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_TARGET_TOUCH
  .endif
  OCall xsi.Scale, eax
  sMax eax, [xbx].POINT.y, ecx
  mov [xbx].POINT.y, ecx
  OCall xsi.Scale, NEO_CHECK_BOX + 2*NEO_CHECK_GAP + 2*NEO_CHECK_RING
  add [xbx].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. A check box is never the default button.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoCheckBox.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_BUTTON
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.OnSetStyle
; Purpose:    Event procedure for BM_SETSTYLE message.
; Arguments:  Arg1: First message parameter, new button style.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoCheckBox.OnSetStyle, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  and eax, BS_TYPEMASK
  and [xsi].dStyle, not BS_TYPEMASK
  or [xsi].dStyle, eax
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.Paint
; Purpose:    Paint focus ring, mark and text.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoCheckBox.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Box:RECT, Focus:RECT

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax

  ;Mark: at the left side, in the middle
  OCall xsi.Scale, NEO_CHECK_BOX
  mov edi, eax
  OCall xsi.Scale, NEO_CHECK_RING + NEO_CHECK_GAP/2
  add eax, Rct.left
  mov Box.left, eax
  add eax, edi
  mov Box.right, eax
  mov eax, Rct.top
  add eax, Rct.bottom
  sub eax, edi
  sar eax, 1
  mov Box.top, eax
  add eax, edi
  mov Box.bottom, eax

  ;Focus: around everything, but only around the text if the row is too low
  CloneRect Focus, RECT ptr [xbx], xax
  OCall xsi.Scale, NEO_CHECK_RING + 2
  add eax, Rct.top
  .if SDWORD ptr eax > Box.top
    OCall xsi.Scale, NEO_CHECK_GAP - NEO_CHECK_RING - 2
    add eax, Box.right
    mov Focus.left, eax
  .endif
  OCall xsi.PaintFocus, addr Focus
  OCall xsi.PaintMark, addr Box

  ;Text
  OCall xsi.Scale, NEO_CHECK_GAP
  add eax, Box.right
  mov Rct.left, eax
  mov eax, NTC_WINDOWTEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_TEXT_DISABLED
  .endif
  OCall xsi.GetColor, eax
  OCall xsi.DrawLabel, addr Rct, eax, DT_LEFT or DT_VCENTER or DT_SINGLELINE or DT_END_ELLIPSIS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.PaintMark
; Purpose:    Paint the box with the check mark.
; Arguments:  Arg1: -> RECT of the mark.
; Return:     Nothing.

Method NeoCheckBox.PaintMark, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov ebx, $32($OCall(xsi.Scale, NEO_RADIUS))
  OCall xsi.PaintMarkFace, pRect, ebx, [xsi].dCheck
  OCall xsi.DrawCheckMark, pRect, [xsi].dCheck, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.PaintMarkFace
; Purpose:    Paint border and face of the mark in the colors of the state.
; Arguments:  Arg1: -> RECT of the mark.
;             Arg2: Corner radius in pixels.
;             Arg3: Zero = empty mark.
; Return:     eax = Color for the symbol on the face.

Method NeoCheckBox.PaintMarkFace, uses xbx xdi xsi, pRect:PRECT, dRadius:DWORD, dMarked:DWORD
  local Rct:RECT, dClrFace:DWORD, dClrBorder:DWORD, dClrSymbol:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrFace, NTC_FACE_DISABLED
    mov dClrBorder, NTC_BORDER_DISABLED
    mov dClrSymbol, NTC_TEXT_DISABLED
  .else
    xor edi, edi                                        ;0 = normal, 1 = hot, 2 = pressed
    .if [xsi].dCtlState & NEOS_KEYPRESSED
      mov edi, 2
    .elseif [xsi].dHotPart != NEO_PART_NONE
      mov edi, 1
      .if [xsi].dPressedPart != NEO_PART_NONE
        mov edi, 2
      .endif
    .endif
    .if dMarked != 0
      lea eax, [edi + NTC_ACCENT]
      mov dClrFace, eax
      mov dClrBorder, eax
      mov dClrSymbol, NTC_ACCENT_TEXT
    .else
      lea eax, [edi + NTC_FACE]
      mov dClrFace, eax
      lea eax, [edi + NTC_TEXT]
      mov dClrSymbol, eax
      mov dClrBorder, NTC_BORDER
      .if edi != 0
        mov dClrBorder, NTC_BORDER_HOT
        mov xcx, [xsi].pTheme
        .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_HIGHCONTRAST
          ;The hot face has the color of a marked one there
          mov dClrFace, NTC_FACE
          mov dClrSymbol, NTC_TEXT
        .endif
      .endif
    .endif
  .endif

  ;Style with edges: a dark mark on the normal face, but not in a switch
  mov eax, Rct.right
  sub eax, Rct.left
  mov ecx, Rct.bottom
  sub ecx, Rct.top
  mov xdx, [xsi].pTheme
  .if eax == ecx && dMarked != 0 && ([xdx].$Obj(NeoTheme).dState & NTS_EDGES) && \
      !([xsi].dCtlState & NEOS_DISABLED)
    lea eax, [edi + NTC_FACE]
    mov dClrFace, eax
    mov dClrBorder, NTC_BORDER
    mov dClrSymbol, NTC_TEXT
  .endif

  OCall xsi.GetColor, dClrBorder
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov edi, $32($OCall(xsi.Scale, 1))
  mov ebx, dRadius
  sub ebx, edi
  neg edi
  GrowRect Rct, edi
  OCall xsi.GetColor, dClrFace
  OCall xsi.FillBox, addr Rct, ebx, eax
  .if $32($OCall(xsi.Scale, NEO_RADIUS)) >= dRadius         ;Not for round marks
    OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN
  .endif
  OCall xsi.GetColor, dClrSymbol
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoCheckBox.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoCheckBoxClass, $MethodAddr(NeoCheckBox.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoCheckBox.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoCheckBox.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoCheckBoxID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
