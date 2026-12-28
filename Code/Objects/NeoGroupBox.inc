; ==================================================================================================
; Title:      NeoGroupBox.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoGroupBox objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoGroupBoxClass, "OAC_NeoGroupBox"
else
  externdef szNeoGroupBoxClass:CHR                          ;Defined in the object library
endif

DEF_NEOGROUPBOX       textequ <DEF_NEOCONTROL>


; --------------------------------------------------------------------------------------------------
; Object:     NeoGroupBox
; Purpose:    Implement a frame with a title around other controls.
; Notes:      - The window consists only of the frame and the title (window region). Painting and mouse
;               of the controls inside are not affected, the order of creation doesn't matter.
;             - Dialog resource: CONTROL "&Title", ID, "OAC_NeoGroupBox", 0, x, y, w, h

Object NeoGroupBox, NeoGroupBoxID, NeoLabel
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  RedefineVariable  pClassName,     offset szNeoGroupBoxClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoGroupBox.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoGroupBox.GetAccess, uses xbx, pInfo:PNEO_ACCESS_INFO
  SetObject xcx
  mov xbx, pInfo
  ACall xcx.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_GroupControlTypeId
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGroupBox.GetIdealSize
; Purpose:    Return the smallest useful size.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoGroupBox.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.GetLabelSize, xbx
  OCall xsi.Scale, 24
  add [xbx].POINT.x, eax
  add [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGroupBox.Layout
; Purpose:    Cut the inner area out of the window.
; Arguments:  None.
; Return:     Nothing.

Method NeoGroupBox.Layout, uses xbx xdi xsi
  local CRect:RECT, TextSize:POINT, sdWidth:SDWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  OCall xsi.GetLabelSize, addr TextSize
  mov sdWidth, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov xbx, $invoke(CreateRectRgn, 0, 0, CRect.right, CRect.bottom)
  mov eax, sdWidth
  sub CRect.right, eax
  sub CRect.bottom, eax
  mov edx, TextSize.y
  .if CRect.right > eax && CRect.bottom > edx
    mov xdi, $invoke(CreateRectRgn, sdWidth, TextSize.y, CRect.right, CRect.bottom)
    invoke CombineRgn, xbx, xbx, xdi, RGN_DIFF
    invoke DeleteObject, xdi
  .endif
  invoke SetWindowRgn, [xsi].hWnd, xbx, TRUE            ;Windows owns the region now
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGroupBox.Paint
; Purpose:    Paint frame and title.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoGroupBox.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, TextSize:POINT, dRadius:DWORD, dPixel:DWORD, dClrText:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.GetLabelSize, addr TextSize

  ;Frame
  mov eax, TextSize.y
  shr eax, 1
  add Rct.top, eax
  mov eax, NTC_BORDER_DISABLED
  mov dClrText, NTC_WINDOWTEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
  .endif
  OCall xsi.GetColor, eax
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov edi, dPixel
  neg edi
  GrowRect Rct, edi
  mov edi, dRadius
  sub edi, dPixel
  OCall xsi.GetColor, [xsi].dBackColor
  OCall xsi.FillBox, addr Rct, edi, eax

  ;Title
  .if TextSize.x != 0
    OCall xsi.Scale, 6
    mov edi, eax
    mov Rct.left, eax
    add eax, TextSize.x
    add eax, edi
    .if SDWORD ptr eax > Rct.right
      mov eax, Rct.right
    .endif
    mov Rct.right, eax
    mov eax, [xbx].RECT.top
    mov Rct.top, eax
    add eax, TextSize.y
    mov Rct.bottom, eax
    OCall xsi.GetColor, [xsi].dBackColor
    OCall xsi.FillBox, addr Rct, 0, eax
    mov edi, $32($OCall(xsi.Scale, 3))
    add Rct.left, edi
    OCall xsi.GetColor, dClrText
    OCall xsi.DrawLabel, addr Rct, eax, DT_LEFT or DT_SINGLELINE or DT_END_ELLIPSIS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGroupBox.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoGroupBox.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoGroupBoxClass, $MethodAddr(NeoGroupBox.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoGroupBox.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoGroupBox.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoGroupBoxID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
