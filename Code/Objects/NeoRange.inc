; ==================================================================================================
; Title:      NeoRange.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoRange objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoRangeClass, "OAC_NeoRange"
else
  externdef szNeoRangeClass:CHR                         ;Defined in the object library
endif

DEF_NEORANGE          textequ <DEF_NEOCONTROL>

;Messages, besides TBM_xxx
NRGM_SETGAP           equ   WM_USER + 290               ;wParam = smallest distance of both values
NRGM_GETACTIVE        equ   WM_USER + 291               ;Return: 0 = lower thumb, 1 = upper thumb


; --------------------------------------------------------------------------------------------------
; Object:     NeoRange
; Purpose:    Implement a slider with two thumbs to choose a lower and an upper value.
; Notes:      - It is a NeoSlider with the same messages and styles. The lower value is
;             TBM_GETSELSTART, the
;               upper one TBM_GETSELEND. TBM_SETSELSTART, TBM_SETSELEND and TBM_SETSEL (16 bits)
;             set them. Set the
;               range first. At the start the values are the ends of the range.
;             - The parent gets WM_HSCROLL or WM_VSCROLL as from NeoSlider. TBM_GETPOS is the value
;             of the thumb
;               that was moved last.
;             - A thumb stops at the other one, or NRGM_SETGAP before it.
;             - Keyboard: Tab goes from the lower to the upper thumb, the other keys are those of
;             NeoSlider.
;             - Screen readers get the thumb that has the focus.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoRange", TBS_NOTICKS | WS_TABSTOP, x, y, w,
;             h

Object NeoRange, NeoRangeID, NeoSlider
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    OnClearSel,     WPARAM, LPARAM
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  RedefineMethod    OnSetMax,       WPARAM, LPARAM
  RedefineMethod    OnSetMin,       WPARAM, LPARAM
  RedefineMethod    OnSetRange,     WPARAM, LPARAM
  RedefineMethod    OnSetSel,       WPARAM, LPARAM
  RedefineMethod    OnSetSelEnd,    WPARAM, LPARAM
  RedefineMethod    OnSetSelStart,  WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    SetPos,         SDWORD
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     Activate,       DWORD
  VirtualMethod     Adjust

  VirtualEvent      OnRangeActive,  NRGM_GETACTIVE
  VirtualEvent      OnRangeGap,     NRGM_SETGAP

  DefineVariable    dActive,        DWORD,      0       ;0 = lower thumb, 1 = upper thumb
  DefineVariable    dGap,           DWORD,      0       ;Smallest distance

  RedefineVariable  pClassName,     offset szNeoRangeClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.Activate
; Purpose:    Choose the thumb for the keyboard. Its value is sdPos.
; Arguments:  Arg1: 0 = lower thumb, 1 = upper thumb.
; Return:     Nothing.

Method NeoRange.Activate, uses xsi, dThumb:DWORD
  SetObject xsi
  mov eax, dThumb
  mov [xsi].dActive, eax
  mov ecx, [xsi].sdSelStart
  .if eax != 0
    mov ecx, [xsi].sdSelEnd
  .endif
  mov [xsi].sdPos, ecx
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.Adjust
; Purpose:    Keep both values in the range and in their order.
; Arguments:  None.
; Return:     Nothing.

Method NeoRange.Adjust, uses xsi
  SetObject xsi
  mov eax, [xsi].sdSelStart
  sMin eax, [xsi].sdMax, eax
  sMax eax, [xsi].sdMin, eax
  mov [xsi].sdSelStart, eax
  mov ecx, [xsi].sdSelEnd
  sMin ecx, [xsi].sdMax, ecx
  sMax ecx, eax, ecx
  mov [xsi].sdSelEnd, ecx
  OCall xsi.Activate, [xsi].dActive
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoRange.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  .if [xsi].dActive == 0
    m2m [xbx].NEO_ACCESS_INFO.sdMax, [xsi].sdSelEnd, eax
  .else
    m2m [xbx].NEO_ACCESS_INFO.sdMin, [xsi].sdSelStart, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnClearSel
; Purpose:    Event procedure for TBM_CLEARSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnClearSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].sdSelStart, [xcx].sdMin, eax
  m2m [xcx].sdSelEnd, [xcx].sdMax, eax
  OCall xcx.Adjust
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  BitSet [xsi].dStyle, TBS_ENABLESELRANGE or TBS_NOTHUMB ;NeoSlider paints the selection, the thumbs come later
  OCall xsi.OnClearSel, 0, 0
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoRange.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DLGC_WANTARROWS
  mov xcx, lParam
  .if xcx != NULL
    .if [xcx].MSG.message == WM_KEYDOWN && [xcx].MSG.wParam == VK_TAB
      invoke GetKeyState, VK_CONTROL
      .if !(eax & 8000h)
        invoke GetKeyState, VK_SHIFT
        and eax, 8000h
        .if (eax == 0 && [xsi].dActive == 0) || (eax != 0 && [xsi].dActive != 0)
          or ebx, DLGC_WANTMESSAGE                      ;To the other thumb
        .endif
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == VK_TAB
    mov eax, [xsi].dActive
    xor eax, 1
    OCall xsi.Activate, eax
  .else
    ACall xsi.OnKeyDown, wParam, lParam                 ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnRangeActive
; Purpose:    Event procedure for NRGM_GETACTIVE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 0 for the lower thumb, 1 for the upper one.

Method NeoRange.OnRangeActive,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dActive
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnRangeGap
; Purpose:    Event procedure for NRGM_SETGAP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnRangeGap,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].dGap, DWORD ptr wParam, eax
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ;Tab comes to the lower thumb, Shift + Tab to the upper one. A click chooses later
  invoke GetKeyState, VK_TAB
  .if eax & 8000h
    invoke GetKeyState, VK_SHIFT
    shr eax, 15
    and eax, 1
    OCall xsi.Activate, eax
  .endif
  ACall xsi.OnSetFocus, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetMax
; Purpose:    Event procedure for TBM_SETRANGEMAX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoRange.OnSetMax, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($ACall(xsi.OnSetMax, wParam, lParam))
  OCall xsi.Adjust
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetMin
; Purpose:    Event procedure for TBM_SETRANGEMIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoRange.OnSetMin, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($ACall(xsi.OnSetMin, wParam, lParam))
  OCall xsi.Adjust
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetRange
; Purpose:    Event procedure for TBM_SETRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnSetRange, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetRange, wParam, lParam
  OCall xsi.Adjust
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetSel
; Purpose:    Event procedure for TBM_SETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoRange.OnSetSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetSel, wParam, lParam
  OCall xsi.Adjust
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetSelEnd
; Purpose:    Event procedure for TBM_SETSELEND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoRange.OnSetSelEnd, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($ACall(xsi.OnSetSelEnd, wParam, lParam))
  OCall xsi.Adjust
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.OnSetSelStart
; Purpose:    Event procedure for TBM_SETSELSTART message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoRange.OnSetSelStart, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdSelStart
  mov eax, DWORD ptr lParam
  sMin eax, [xsi].sdSelEnd, eax
  mov [xsi].sdSelStart, eax
  OCall xsi.Adjust
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.Paint
; Purpose:    Paint the track and both thumbs.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoRange.Paint, uses xbx xdi xsi, pRect:PRECT
  local Track:NEO_SLIDER_TRACK, Rct:RECT, dThumb:DWORD, dClrFill:DWORD

  SetObject xsi
  ACall xsi.Paint, pRect
  OCall xsi.GetTrack, addr Track
  ;The active thumb is above the other one
  mov eax, [xsi].dActive
  xor eax, 1
  mov dThumb, eax
  mov edi, 2
  .repeat
    mov eax, [xsi].sdSelStart
    .if dThumb != 0
      mov eax, [xsi].sdSelEnd
    .endif
    mov ebx, eax
    mov ebx, $32($OCall(xsi.PosToPixel, ebx, addr Track))
    mov Rct.left, ebx
    mov Rct.right, ebx
    mov eax, Track.sdCenter
    mov Rct.top, eax
    mov Rct.bottom, eax
    .ifBitSet [xsi].dStyle, TBS_VERT
      mov Rct.top, ebx
      mov Rct.bottom, ebx
      mov Rct.left, eax
      mov Rct.right, eax
    .endif
    mov ebx, Track.sdThumb
    shr ebx, 1
    GrowRect Rct, ebx
    mov dClrFill, NTC_ACCENT
    mov eax, dThumb
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov dClrFill, NTC_BORDER_DISABLED
    .elseif [xsi].dPressedPart != NEO_PART_NONE && eax == [xsi].dActive
      mov dClrFill, NTC_ACCENT_PRESSED
    .elseif [xsi].dHotPart != NEO_PART_NONE
      mov dClrFill, NTC_ACCENT_HOT
    .endif
    ;A line around it separates the thumbs if they are at the same place
    OCall xsi.Scale, 1
    mov ecx, eax
    add ecx, ebx
    GrowRect Rct, eax
    mov ebx, ecx
    OCall xsi.GetColor, [xsi].dBackColor
    OCall xsi.FillBox, addr Rct, ebx, eax
    mov ebx, $32($OCall(xsi.Scale, -1))
    GrowRect Rct, ebx
    mov ebx, Track.sdThumb
    shr ebx, 1
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      ;Narrow raised thumb like in NeoSlider
      mov eax, ebx
      shr eax, 1
      .ifBitSet [xsi].dStyle, TBS_VERT
        add Rct.top, eax
        sub Rct.bottom, eax
      .else
        add Rct.left, eax
        sub Rct.right, eax
      .endif
      OCall xsi.GetColor, NTC_BUTTON
      OCall xsi.FillBox, addr Rct, 0, eax
      OCall xsi.PaintEdge, addr Rct, NEO_EDGE_RAISED
    .else
      OCall xsi.GetColor, dClrFill
      OCall xsi.FillBox, addr Rct, ebx, eax
    .endif

    ;Point in the thumb of the keyboard
    mov eax, [xsi].dCtlState
    and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
    mov ecx, dThumb
    .if eax == NEOS_FOCUSED && ecx == [xsi].dActive
      mov xdx, [xsi].pTheme
      .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
        mov ebx, $32($OCall(xsi.Scale, -3))
        GrowRect Rct, ebx
        OCall xsi.PaintDots, addr Rct
        .break
      .endif
      mov ebx, Track.sdThumb
      shr ebx, 2
      neg ebx
      GrowRect Rct, ebx
      neg ebx
      OCall xsi.GetColor, NTC_ACCENT_TEXT
      OCall xsi.FillBox, addr Rct, ebx, eax
    .endif
    xor dThumb, 1
    dec edi
  .until edi == 0
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.PartPress
; Purpose:    The mouse button was pressed. The nearer thumb is moved.
; Arguments:  Arg1: Part.
;             Arg2: X in client coordinates.
;             Arg3: Y in client coordinates.
; Return:     Nothing.

Method NeoRange.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Track:NEO_SLIDER_TRACK, sdMouse:SDWORD, sdFrom:SDWORD, sdTo:SDWORD

  SetObject xsi
  OCall xsi.GetTrack, addr Track
  m2m sdMouse, sdX, eax
  .ifBitSet [xsi].dStyle, TBS_VERT
    m2m sdMouse, sdY, eax
  .endif
  mov sdFrom, $32($OCall(xsi.PosToPixel, [xsi].sdSelStart, addr Track))
  mov sdTo, $32($OCall(xsi.PosToPixel, [xsi].sdSelEnd, addr Track))
  mov ebx, sdMouse
  sub ebx, sdFrom
  .if SDWORD ptr ebx < 0
    neg ebx
  .endif
  mov edi, sdMouse
  sub edi, sdTo
  .if SDWORD ptr edi < 0
    neg edi
  .endif
  xor ecx, ecx
  .if ebx > edi
    inc ecx
  .elseif ebx == edi
    ;Same distance: the one that can move to this side
    mov eax, [xsi].sdSelStart
    .if eax == [xsi].sdMin
      inc ecx
    .elseif eax == [xsi].sdSelEnd
      mov eax, [xsi].sdMax
      .if eax != [xsi].sdSelEnd
        mov ebx, $32($OCall(xsi.PixelToPos, sdMouse, addr Track))
        xor ecx, ecx
        .if SDWORD ptr ebx >= [xsi].sdSelEnd
          inc ecx
        .endif
      .endif
    .endif
  .endif
  mov ebx, ecx
  OCall xsi.Activate, ebx
  ACall xsi.PartPress, dPart, sdX, sdY                  ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.SetPos
; Purpose:    Set the value of the active thumb.
; Arguments:  Arg1: New value.
; Return:     eax = TRUE if it has changed.

Method NeoRange.SetPos, uses xbx xsi, sdNewPos:SDWORD
  SetObject xsi
  mov ebx, sdNewPos
  .if [xsi].dActive == 0
    mov ecx, [xsi].sdSelEnd
    sub ecx, [xsi].dGap
    sMin ebx, ecx, ebx
  .else
    mov ecx, [xsi].sdSelStart
    add ecx, [xsi].dGap
    sMax ebx, ecx, ebx
  .endif
  mov ebx, $32($ACall(xsi.SetPos, ebx))
  mov eax, [xsi].sdPos
  .if [xsi].dActive == 0
    mov [xsi].sdSelStart, eax
  .else
    mov [xsi].sdSelEnd, eax
  .endif
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoRange.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoRangeClass, $MethodAddr(NeoRange.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoRange.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoRange.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoRangeID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
