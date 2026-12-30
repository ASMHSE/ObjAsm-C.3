; ==================================================================================================
; Title:      NeoColorPanel.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoColorPanel objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - The parts stay inside of the focus mark. They covered its line and looked clipped.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoColorPanelClass, "OAC_NeoColorPanel"
else
  externdef szNeoColorPanelClass:CHR                    ;Defined in the object library
endif

DEF_NEOCOLORPANEL     textequ <DEF_NEOCONTROL>

ifndef BM_GETCOLOR
BM_GETCOLOR           equ   WM_USER + 100
BM_SETCOLOR           equ   WM_USER + 101
endif

;Messages
NCPM_GETALPHA         equ   WM_USER + 220               ;Return 0 = transparent to 255 = solid
NCPM_SETALPHA         equ   WM_USER + 221               ;wParam = 0 to 255
NCPM_SHOWALPHA        equ   WM_USER + 222               ;wParam = TRUE: show the bar for the transparency
NCPM_SETOLDCOLOR      equ   WM_USER + 223               ;lParam = COLORREF to compare with
NCPM_SETSAVED         equ   WM_USER + 224               ;lParam -> 16 COLORREFs, NULL = none
NCPM_SAVECOLOR        equ   WM_USER + 225               ;Put the color into the next place of the 16

;Notification with WM_COMMAND
NCPN_CHANGE           equ   1                           ;The user has changed the color

NCP_SAVED_MAX         equ   16
NCP_HUE_MAX           equ   1530                        ;6 * 255 steps


; --------------------------------------------------------------------------------------------------
; Object:     NeoColorPanel
; Purpose:    Implement a panel to choose any color with the mouse, a finger or the keyboard.
; Notes:      - Field: saturation from left to right, brightness from bottom to top. Bar beside it:
;             hue. Second bar
;               with NCPM_SHOWALPHA: transparency. Strip below: old and new color, a click on the
;             old one takes
;               it back. NCPM_SETSAVED shows 16 saved colors below that, the array belongs to the
;             caller.
;             - BM_GETCOLOR and BM_SETCOLOR (lParam = COLORREF) read and set the color.
;             - The parent gets WM_COMMAND with NCPN_CHANGE while the user is changing the color.
;             - Keyboard: arrows = field, Page up and Page down = hue, with Ctrl = transparency.
;             Ctrl+Left and
;               Ctrl+Right = saved colors. Shift makes larger steps.
;             - NeoColorDialog has this panel and fields for the numbers.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoColorPanel", WS_TABSTOP, x, y, w, h

Object NeoColorPanel, NeoColorPanelID, NeoControl
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  VirtualMethod     GetPartRect,    DWORD, PRECT
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  VirtualMethod     SaveColor
  VirtualMethod     SetColor,       COLORREF
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnPanGetAlpha,  NCPM_GETALPHA
  VirtualEvent      OnPanGetColor,  BM_GETCOLOR
  VirtualEvent      OnPanOldColor,  NCPM_SETOLDCOLOR
  VirtualEvent      OnPanSave,      NCPM_SAVECOLOR
  VirtualEvent      OnPanSetAlpha,  NCPM_SETALPHA
  VirtualEvent      OnPanSetColor,  BM_SETCOLOR
  VirtualEvent      OnPanSetSaved,  NCPM_SETSAVED
  VirtualEvent      OnPanShowAlpha, NCPM_SHOWALPHA

  Private
  StaticMethod      Changed
  StaticMethod      HueToPixel,     DWORD
  StaticMethod      MovePoint,      SDWORD, SDWORD
  StaticMethod      PaintBars,      PRECT, DWORD
  StaticMethod      PaintField,     PRECT
  StaticMethod      PaintFrame,     PRECT, DWORD
  StaticMethod      PickSaved,      DWORD
  StaticMethod      SwapColor,      COLORREF
  StaticMethod      UpdateColor
  PrivateEnd

  DefineVariable    Color,          COLORREF,   0
  DefineVariable    OldColor,       COLORREF,   0
  DefineVariable    dHue,           DWORD,      0       ;0 to NCP_HUE_MAX - 1
  DefineVariable    dSat,           DWORD,      0       ;0 to 255
  DefineVariable    dVal,           DWORD,      0       ;0 to 255
  DefineVariable    dAlpha,         DWORD,      255
  DefineVariable    dShowAlpha,     DWORD,      FALSE
  DefineVariable    dNextSaved,     DWORD,      0       ;Place for the next saved color
  DefineVariable    pSaved,         POINTER,    NULL    ;-> 16 COLORREFs

  RedefineVariable  pClassName,     offset szNeoColorPanelClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NCP_RING              equ   3                           ;Space for the focus ring at 96 DPI
NCP_INSET             equ   6                           ;Between the focus ring and the parts. The marks of the
                                                        ;  bars are 4 larger than the bars
NCP_BAR               equ   20                          ;Width of a bar
NCP_BAR_TOUCH         equ   36
NCP_GAP               equ   8
NCP_STRIP             equ   24                          ;Height of old and new color
NCP_CELL              equ   18                          ;Height of a saved color
NCP_CELL_TOUCH        equ   32
NCP_CELL_GAP          equ   4

NCP_PART_FIELD        equ   1
NCP_PART_HUE          equ   2
NCP_PART_ALPHA        equ   3
NCP_PART_OLD          equ   4
NCP_PART_NEW          equ   5
NCP_PART_SAVED        equ   16                          ;16 to 31

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.Changed
; Purpose:    The user has changed the color: paint it and tell the parent.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorPanel.Changed, uses xsi
  SetObject xsi
  OCall xsi.Invalidate
  OCall xsi.NotifyAccess
  OCall xsi.SendCommand, NCPN_CHANGE                    ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.GetAccess
; Purpose:    Describe the control for screen readers. The name contains the color.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoColorPanel.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local cText[64]:CHR

  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_CustomControlTypeId
  .if [xbx].NEO_ACCESS_INFO.pName != NULL
    mov edi, $32($OCall(xsi.SwapColor, [xsi].Color))
    invoke wsprintf, addr cText, $OfsCStr("Color panel, #%06X"), edi
    OCall xsi.CopyAccessText, [xbx].NEO_ACCESS_INFO.pName, addr cText
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_NAME
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.GetPartRect
; Purpose:    Return the place of a part.
; Arguments:  Arg1: NCP_PART_xxx.
;             Arg2: -> RECT.
; Return:     Nothing. The RECT is empty if the part doesn't exist.

Method NeoColorPanel.GetPartRect, uses xbx xdi xsi, dPart:DWORD, pRect:PRECT
  local sdBar:SDWORD, sdGap:SDWORD, sdCell:SDWORD, sdSpace:SDWORD, dIndex:DWORD, dRow:DWORD

  SetObject xsi
  mov xbx, pRect
  assume xbx:PRECT
  invoke GetClientRect, [xsi].hWnd, xbx
  OCall xsi.Scale, NCP_RING + NCP_INSET
  add [xbx].left, eax
  add [xbx].top, eax
  sub [xbx].right, eax
  sub [xbx].bottom, eax

  mov sdBar, NCP_BAR
  mov sdCell, NCP_CELL
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov sdBar, NCP_BAR_TOUCH
    mov sdCell, NCP_CELL_TOUCH
  .endif
  mov sdBar, $32($OCall(xsi.Scale, sdBar))
  mov sdCell, $32($OCall(xsi.Scale, sdCell))
  mov sdGap, $32($OCall(xsi.Scale, NCP_GAP))
  mov sdSpace, $32($OCall(xsi.Scale, NCP_CELL_GAP))

  ;Saved colors: two rows of eight
  .if dPart >= NCP_PART_SAVED
    .if [xsi].pSaved == NULL
      invoke SetRectEmpty, xbx
    .else
      mov eax, dPart
      sub eax, NCP_PART_SAVED
      mov ecx, eax
      shr eax, 3
      mov dRow, eax
      and ecx, 7
      mov dIndex, ecx
      mov edi, [xbx].right
      sub edi, [xbx].left
      add edi, sdSpace                                  ;edi = width of 8 cells with their space
      mov eax, edi
      mul dIndex
      shr eax, 3
      mov ecx, eax
      mov eax, dIndex
      inc eax
      mul edi
      shr eax, 3
      sub eax, sdSpace
      add eax, [xbx].left
      mov [xbx].right, eax
      add [xbx].left, ecx
      .if dRow == 0
        mov eax, sdCell
        add eax, sdSpace
        sub [xbx].bottom, eax
      .endif
      mov eax, [xbx].bottom
      sub eax, sdCell
      mov [xbx].top, eax
    .endif
    ExitMethod
  .endif

  .if [xsi].pSaved != NULL
    mov eax, sdCell
    add eax, eax
    add eax, sdSpace
    add eax, sdGap
    sub [xbx].bottom, eax
  .endif

  ;Old and new color
  OCall xsi.Scale, NCP_STRIP
  .if dPart == NCP_PART_OLD || dPart == NCP_PART_NEW
    mov ecx, [xbx].bottom
    sub ecx, eax
    mov [xbx].top, ecx
    mov eax, [xbx].left
    add eax, [xbx].right
    sar eax, 1
    .if dPart == NCP_PART_OLD
      mov [xbx].right, eax
    .else
      mov [xbx].left, eax
    .endif
    ExitMethod
  .endif
  add eax, sdGap
  sub [xbx].bottom, eax

  ;Bars at the right side
  .if [xsi].dShowAlpha != FALSE
    .if dPart == NCP_PART_ALPHA
      mov eax, [xbx].right
      sub eax, sdBar
      mov [xbx].left, eax
      ExitMethod
    .endif
    mov eax, sdBar
    add eax, sdGap
    sub [xbx].right, eax
  .elseif dPart == NCP_PART_ALPHA
    invoke SetRectEmpty, xbx
    ExitMethod
  .endif
  mov eax, [xbx].right
  sub eax, sdBar
  .if dPart == NCP_PART_HUE
    mov [xbx].left, eax
  .else
    sub eax, sdGap
    mov [xbx].right, eax
  .endif
  assume xbx:NOTHING
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.HueToPixel
; Purpose:    Return the pure color of a hue.
; Arguments:  Arg1: Hue, 0 to NCP_HUE_MAX - 1.
; Return:     eax = 00RRGGBB.

Method NeoColorPanel.HueToPixel,, dValue:DWORD
  mov eax, dValue
  xor edx, edx
  mov ecx, 255
  div ecx
  .if eax == 0                                          ;Red to yellow
    mov eax, edx
    shl eax, 8
    or eax, 0FF0000h
  .elseif eax == 1                                      ;Yellow to green
    mov eax, 255
    sub eax, edx
    shl eax, 16
    or eax, 000FF00h
  .elseif eax == 2                                      ;Green to cyan
    mov eax, edx
    or eax, 000FF00h
  .elseif eax == 3                                      ;Cyan to blue
    mov eax, 255
    sub eax, edx
    shl eax, 8
    or eax, 00000FFh
  .elseif eax == 4                                      ;Blue to magenta
    mov eax, edx
    shl eax, 16
    or eax, 00000FFh
  .else                                                 ;Magenta to red
    mov eax, 255
    sub eax, edx
    or eax, 0FF0000h
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.MovePoint
; Purpose:    Take the value at a mouse position into the pressed part.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     Nothing.

Method NeoColorPanel.MovePoint, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetPartRect, [xsi].dPressedPart, addr Rct
  ;ebx = steps from the left side, edi = steps from the bottom
  mov ecx, Rct.right
  sub ecx, Rct.left
  dec ecx
  mov eax, sdX
  sub eax, Rct.left
  .if SDWORD ptr eax < 0
    xor eax, eax
  .elseif SDWORD ptr eax > ecx
    mov eax, ecx
  .endif
  mov ebx, eax
  .if SDWORD ptr ecx > 0
    mov Rct.right, ecx
    mov ebx, $32($invoke(MulDiv, ebx, 255, Rct.right))
  .endif
  mov ecx, Rct.bottom
  sub ecx, Rct.top
  dec ecx
  .if SDWORD ptr ecx > 0
    mov eax, Rct.bottom
    dec eax
    sub eax, sdY
    .if SDWORD ptr eax < 0
      xor eax, eax
    .elseif SDWORD ptr eax > ecx
      mov eax, ecx
    .endif
    mov edi, eax
    mov Rct.bottom, ecx
    .if [xsi].dPressedPart == NCP_PART_HUE
      mov eax, Rct.bottom                               ;Red is at the top
      sub eax, edi
      mov edi, eax
      mov [xsi].dHue, $32($invoke(MulDiv, edi, NCP_HUE_MAX - 1, Rct.bottom))
    .else
      mov edi, $32($invoke(MulDiv, edi, 255, Rct.bottom))
      .if [xsi].dPressedPart == NCP_PART_FIELD
        mov [xsi].dSat, ebx
        mov [xsi].dVal, edi
      .else
        mov [xsi].dAlpha, edi
      .endif
    .endif
    OCall xsi.UpdateColor
    OCall xsi.Changed                                   ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_WANTARROWS.

Method NeoColorPanel.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dCtrl:DWORD, dKey:DWORD

  SetObject xsi
  m2m dKey, DWORD ptr wParam, eax
  invoke GetKeyState, VK_CONTROL
  and eax, 8000h
  mov dCtrl, eax
  mov ebx, 1                                            ;ebx = step
  invoke GetKeyState, VK_SHIFT
  .if eax & 8000h
    mov ebx, 16
  .endif
  mov ecx, dKey
  .if dCtrl != 0 && (ecx == VK_LEFT || ecx == VK_RIGHT)
    .if [xsi].pSaved != NULL
      mov eax, [xsi].dNextSaved
      .if ecx == VK_LEFT
        dec eax
      .else
        inc eax
      .endif
      and eax, NCP_SAVED_MAX - 1
      OCall xsi.PickSaved, eax                          ;Last call, it can destroy the object
    .endif
    xor eax, eax
    ExitMethod
  .endif

  .if ecx == VK_LEFT || ecx == VK_DOWN || ecx == VK_NEXT
    neg ebx
  .elseif ecx != VK_RIGHT && ecx != VK_UP && ecx != VK_PRIOR
    xor eax, eax
    ExitMethod
  .endif
  .if ecx == VK_LEFT || ecx == VK_RIGHT
    lea xdi, [xsi].dSat
  .elseif ecx == VK_UP || ecx == VK_DOWN
    lea xdi, [xsi].dVal
  .elseif dCtrl != 0
    .if [xsi].dShowAlpha == FALSE
      xor eax, eax
      ExitMethod
    .endif
    lea xdi, [xsi].dAlpha
  .else
    ;The hue is a circle
    imul ebx, -6                                        ;Page up goes up on the bar
    mov eax, [xsi].dHue
    add eax, ebx
    .if SDWORD ptr eax < 0
      add eax, NCP_HUE_MAX
    .elseif eax >= NCP_HUE_MAX
      sub eax, NCP_HUE_MAX
    .endif
    mov [xsi].dHue, eax
    xor edi, edi
  .endif
  .if xdi != 0
    mov eax, [xdi]
    add eax, ebx
    .if SDWORD ptr eax < 0
      xor eax, eax
    .elseif eax > 255
      mov eax, 255
    .endif
    mov [xdi], eax
  .endif
  OCall xsi.UpdateColor
  OCall xsi.Changed                                     ;Last call, it can destroy the object
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanGetAlpha
; Purpose:    Event procedure for NCPM_GETALPHA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 0 to 255.

Method NeoColorPanel.OnPanGetAlpha,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dAlpha
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanGetColor
; Purpose:    Event procedure for BM_GETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = COLORREF.

Method NeoColorPanel.OnPanGetColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Color
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanOldColor
; Purpose:    Event procedure for NCPM_SETOLDCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnPanOldColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr lParam
  and eax, 0FFFFFFh
  mov [xcx].OldColor, eax
  OCall xcx.Invalidate
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanSave
; Purpose:    Event procedure for NCPM_SAVECOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnPanSave,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SaveColor
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanSetAlpha
; Purpose:    Event procedure for NCPM_SETALPHA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnPanSetAlpha,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax > 255
    mov eax, 255
  .endif
  mov [xcx].dAlpha, eax
  OCall xcx.Invalidate
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanSetColor
; Purpose:    Event procedure for BM_SETCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnPanSetColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetColor, DWORD ptr lParam
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanSetSaved
; Purpose:    Event procedure for NCPM_SETSAVED message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnPanSetSaved, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xcx, lParam
  mov [xsi].pSaved, xcx
  ;The first white place is the next one
  xor edx, edx
  .if xcx != NULL
    .while edx < NCP_SAVED_MAX
      .break .if DWORD ptr [xcx + 4*xdx] == 0FFFFFFh
      inc edx
    .endw
    and edx, NCP_SAVED_MAX - 1
  .endif
  mov [xsi].dNextSaved, edx
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.OnPanShowAlpha
; Purpose:    Event procedure for NCPM_SHOWALPHA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoColorPanel.OnPanShowAlpha,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].dShowAlpha, DWORD ptr wParam, eax
  OCall xcx.Invalidate
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.Paint
; Purpose:    Paint all parts.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoColorPanel.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Mark:RECT, sdPos:SDWORD, dClrMark:DWORD, sdPixel:SDWORD

  SetObject xsi
  OCall xsi.PaintFocus, pRect
  mov sdPixel, $32($OCall(xsi.Scale, 1))

  ;Field with a circle at the color
  OCall xsi.GetPartRect, NCP_PART_FIELD, addr Rct
  OCall xsi.PaintField, addr Rct
  mov ebx, Rct.right
  sub ebx, Rct.left
  dec ebx
  mov sdPos, $32($invoke(MulDiv, [xsi].dSat, ebx, 255))
  mov eax, Rct.left
  add eax, sdPos
  mov Mark.left, eax
  mov ebx, Rct.bottom
  sub ebx, Rct.top
  dec ebx
  mov sdPos, $32($invoke(MulDiv, [xsi].dVal, ebx, 255))
  mov eax, Rct.bottom
  dec eax
  sub eax, sdPos
  mov Mark.top, eax
  mov ebx, $32($OCall(xsi.Scale, 8))
  ;The circle stays inside of the field
  mov eax, Rct.left
  add eax, ebx
  mov ecx, Rct.right
  sub ecx, ebx
  dec ecx
  sMin Mark.left, ecx, edx
  sMax edx, eax, edx
  mov Mark.left, edx
  inc edx
  mov Mark.right, edx
  mov eax, Rct.top
  add eax, ebx
  mov ecx, Rct.bottom
  sub ecx, ebx
  dec ecx
  sMin Mark.top, ecx, edx
  sMax edx, eax, edx
  mov Mark.top, edx
  inc edx
  mov Mark.bottom, edx
  GrowRect Mark, ebx
  OCall xsi.FillBox, addr Mark, ebx, 000000h
  mov edi, sdPixel
  sub ebx, edi
  neg edi
  GrowRect Mark, edi
  OCall xsi.FillBox, addr Mark, ebx, 0FFFFFFh
  add edi, edi
  add ebx, edi
  GrowRect Mark, edi
  m2m dClrMark, [xsi].Color, eax
  OCall xsi.FillBox, addr Mark, ebx, dClrMark

  ;Hue and transparency
  mov ebx, NCP_PART_HUE
  .while ebx <= NCP_PART_ALPHA
    OCall xsi.GetPartRect, ebx, addr Rct
    mov eax, Rct.right
    .if SDWORD ptr eax > Rct.left
      OCall xsi.PaintBars, addr Rct, ebx
      mov edi, Rct.bottom
      sub edi, Rct.top
      dec edi
      .if ebx == NCP_PART_HUE
        invoke MulDiv, [xsi].dHue, edi, NCP_HUE_MAX - 1
        add eax, Rct.top
      .else
        invoke MulDiv, [xsi].dAlpha, edi, 255
        mov ecx, Rct.bottom
        dec ecx
        sub ecx, eax
        mov eax, ecx
      .endif
      mov Mark.top, eax
      inc eax
      mov Mark.bottom, eax
      m2m Mark.left, Rct.left, eax
      m2m Mark.right, Rct.right, eax
      OCall xsi.Scale, 4
      mov edi, eax
      GrowRect Mark, edi
      OCall xsi.PaintFrame, addr Mark, ebx
    .endif
    inc ebx
  .endw

  ;Old and new color
  mov ebx, NCP_PART_OLD
  .while ebx <= NCP_PART_NEW
    OCall xsi.GetPartRect, ebx, addr Rct
    mov eax, [xsi].OldColor
    .if ebx == NCP_PART_NEW
      mov eax, [xsi].Color
    .endif
    mov edi, eax
    OCall xsi.FillBox, addr Rct, 0, edi
    inc ebx
  .endw

  ;Saved colors
  .if [xsi].pSaved != NULL
    xor ebx, ebx
    .while ebx < NCP_SAVED_MAX
      lea eax, [ebx + NCP_PART_SAVED]
      mov edi, eax
      OCall xsi.GetPartRect, edi, addr Rct
      mov eax, NTC_BORDER
      .if edi == [xsi].dHotPart
        mov eax, NTC_BORDER_HOT
      .endif
      OCall xsi.GetColor, eax
      mov edi, eax
      OCall xsi.FillBox, addr Rct, 0, edi
      mov edi, sdPixel
      neg edi
      GrowRect Rct, edi
      mov xcx, [xsi].pSaved
      mov eax, [xcx + 4*xbx]
      mov edi, eax
      OCall xsi.FillBox, addr Rct, 0, edi
      inc ebx
    .endw
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PaintBars
; Purpose:    Paint the bar for the hue or the one for the transparency.
; Arguments:  Arg1: -> RECT inside of the window.
;             Arg2: NCP_PART_HUE or NCP_PART_ALPHA.
; Return:     Nothing.

Method NeoColorPanel.PaintBars, uses xbx xdi xsi, pRect:PRECT, dPart:DWORD
  local sdHeight:SDWORD, sdRow:SDWORD, Row:RECT, dValue:DWORD, dClrNow:DWORD, dClrMix:DWORD
  local sdCell:SDWORD, dBack:DWORD, Cell:RECT, dPortion:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Row, RECT ptr [xbx], xax
  mov eax, Row.bottom
  sub eax, Row.top
  dec eax
  mov sdHeight, eax
  m2m dClrNow, [xsi].Color, eax
  mov eax, Row.right
  sub eax, Row.left
  shr eax, 1
  mov sdCell, eax                                       ;Half of the width: checkerboard
  m2z sdRow
  mov eax, sdHeight
  .if SDWORD ptr eax > 0 && sdCell != 0
    .while TRUE
      mov eax, sdRow
      .break .if SDWORD ptr eax > sdHeight
      add eax, [xbx].RECT.top
      mov Row.top, eax
      inc eax
      mov Row.bottom, eax
      .if dPart == NCP_PART_HUE
        mov dValue, $32($invoke(MulDiv, sdRow, NCP_HUE_MAX - 1, sdHeight))
        OCall xsi.HueToPixel, dValue
        OCall xsi.SwapColor, eax
        mov edi, eax
        OCall xsi.FillBox, addr Row, 0, edi
      .else
        mov eax, $32($invoke(MulDiv, sdRow, 255, sdHeight))
        mov ecx, 255
        sub ecx, eax
        mov dValue, ecx                                 ;Transparency of the row
        CloneRect Cell, Row, xax
        mov eax, Cell.left
        add eax, sdCell
        mov Cell.right, eax
        mov eax, sdRow
        xor edx, edx
        div sdCell
        and eax, 1
        mov dBack, 0FFh
        .if eax != 0
          mov dBack, 0C0h
        .endif
        mov edi, 2
        .while edi != 0
          ;Each channel: (color*alpha + background*(255 - alpha))/255
          m2z dClrMix
          xor ecx, ecx
          .while ecx < 24
            mov eax, dClrNow
            shr eax, cl
            and eax, 0FFh
            mul dValue
            mov dPortion, eax                           ;No push: locals can be relative to xsp
            mov eax, 255
            sub eax, dValue
            mul dBack
            add eax, dPortion
            xor edx, edx
            push xcx
            mov ecx, 255
            div ecx
            pop xcx
            shl eax, cl
            or dClrMix, eax
            add ecx, 8
          .endw
          OCall xsi.FillBox, addr Cell, 0, dClrMix
          m2m Cell.left, Cell.right, eax
          m2m Cell.right, Row.right, eax
          xor dBack, 03Fh                               ;The other color of the checkerboard
          dec edi
        .endw
      .endif
      inc sdRow
    .endw
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PaintField
; Purpose:    Paint saturation and brightness of the hue. It writes the pixels itself.
; Arguments:  Arg1: -> RECT inside of the window.
; Return:     Nothing.

Method NeoColorPanel.PaintField, uses xbx xdi xsi, pRect:PRECT
  local sdWidth:SDWORD, sdHeight:SDWORD, sdRow:SDWORD, dValue:DWORD, dPure:DWORD, dStride:DWORD
  local sdRed:SDWORD, sdGreen:SDWORD, sdBlue:SDWORD, sdStep[3]:SDWORD, sdCount:SDWORD

  SetObject xsi
  mov xbx, pRect
  mov eax, [xbx].RECT.right
  sub eax, [xbx].RECT.left
  mov sdWidth, eax
  mov ecx, [xbx].RECT.bottom
  sub ecx, [xbx].RECT.top
  mov sdHeight, ecx
  mov edx, [xbx].RECT.right
  mov edi, [xbx].RECT.bottom
  .if SDWORD ptr eax > 1 && SDWORD ptr ecx > 1 && [xsi].Canvas.pPixels != NULL && \
      edx <= [xsi].Canvas.dWidth && edi <= [xsi].Canvas.dHeight
    invoke GdiFlush
    mov eax, [xbx].RECT.top
    mul [xsi].Canvas.dWidth
    add eax, [xbx].RECT.left
    mov xdi, [xsi].Canvas.pPixels
    lea xdi, [xdi + 4*xax]
    mov eax, [xsi].Canvas.dWidth
    sub eax, sdWidth
    shl eax, 2
    mov dStride, eax                                    ;From the end of a row to the next one
    OCall xsi.HueToPixel, [xsi].dHue
    mov dPure, eax
    m2z sdRow
    .while TRUE
      mov eax, sdRow
      .break .if SDWORD ptr eax >= sdHeight
      ;Brightness of the row
      mov ecx, sdHeight
      dec ecx
      sub ecx, eax
      mov eax, 255
      mul ecx
      mov ecx, sdHeight
      dec ecx
      div ecx
      mov dValue, eax

      ;From gray at the left side to the pure color at the right side, 16 bits behind the point
      xor ecx, ecx
      .while ecx < 3
        mov eax, dPure                                  ;Blue, green, red
        .if ecx == 1
          shr eax, 8
        .elseif ecx == 2
          shr eax, 16
        .endif
        and eax, 0FFh
        sub eax, 255
        imul eax, dValue
        imul eax, 257                                   ;65536/255
        cdq
        mov ebx, sdWidth
        dec ebx
        idiv ebx
        mov sdStep[4*xcx], eax
        inc ecx
      .endw
      mov eax, dValue
      shl eax, 16
      add eax, 8000h
      mov sdRed, eax
      mov sdGreen, eax
      mov sdBlue, eax
      m2m sdCount, sdWidth, eax
      .while sdCount != 0
        mov eax, sdRed
        and eax, 0FF0000h
        mov ecx, sdGreen
        shr ecx, 8
        and ecx, 0FF00h
        or eax, ecx
        mov ecx, sdBlue
        shr ecx, 16
        and ecx, 0FFh
        or eax, ecx
        or eax, 0FF000000h
        mov [xdi], eax
        add xdi, 4
        mov eax, sdStep[2*sizeof(SDWORD)]
        add sdRed, eax
        mov eax, sdStep[1*sizeof(SDWORD)]
        add sdGreen, eax
        mov eax, sdStep[0*sizeof(SDWORD)]
        add sdBlue, eax
        dec sdCount
      .endw
      mov eax, dStride
      add xdi, xax
      inc sdRow
    .endw
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PaintFrame
; Purpose:    Paint the mark of a bar, a frame around the value.
; Arguments:  Arg1: -> RECT.
;             Arg2: NCP_PART_HUE or NCP_PART_ALPHA.
; Return:     Nothing.

Method NeoColorPanel.PaintFrame, uses xbx xdi xsi, pRect:PRECT, dPart:DWORD
  local Rct:RECT, dRadius:DWORD, sdPixel:SDWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dRadius, $32($OCall(xsi.Scale, 3))
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.FillBox, addr Rct, dRadius, 000000h
  mov edi, sdPixel
  neg edi
  GrowRect Rct, edi
  OCall xsi.FillBox, addr Rct, dRadius, 0FFFFFFh
  add edi, edi
  GrowRect Rct, edi
  .if dPart == NCP_PART_HUE
    OCall xsi.HueToPixel, [xsi].dHue
    OCall xsi.SwapColor, eax
  .else
    mov eax, [xsi].Color
  .endif
  mov edi, eax
  OCall xsi.FillBox, addr Rct, 0, edi
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = NCP_PART_xxx or NEO_PART_NONE.

Method NeoColorPanel.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT, Pnt:POINT

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  mov ebx, NCP_PART_FIELD
  .while ebx < NCP_PART_SAVED + NCP_SAVED_MAX
    OCall xsi.GetPartRect, ebx, addr Rct
    invoke IsPntInRect, addr Pnt, addr Rct
    .if eax != FALSE
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
    .if ebx == NCP_PART_NEW
      mov ebx, NCP_PART_SAVED
    .endif
  .endw
  mov eax, NEO_PART_NONE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PartDrag
; Purpose:    The mouse moves with a pressed part.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     Nothing.

Method NeoColorPanel.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dPressedPart <= NCP_PART_ALPHA
    OCall xsi.MovePoint, sdX, sdY                       ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PartPress
; Purpose:    A part was pressed.
; Arguments:  Arg1: NCP_PART_xxx.
;             Arg2: X in client coordinates.
;             Arg3: Y in client coordinates.
; Return:     Nothing.

Method NeoColorPanel.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if dPart <= NCP_PART_ALPHA
    OCall xsi.MovePoint, sdX, sdY                       ;Last call, it can destroy the object
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: NCP_PART_xxx.
;             Arg2: TRUE = the mouse is still on the part.
; Return:     Nothing.

Method NeoColorPanel.PartRelease, uses xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dInside != FALSE
    .if dPart == NCP_PART_OLD
      OCall xsi.SetColor, [xsi].OldColor
      OCall xsi.Changed                                 ;Last call, it can destroy the object
    .elseif dPart >= NCP_PART_SAVED
      mov eax, dPart
      sub eax, NCP_PART_SAVED
      OCall xsi.PickSaved, eax                          ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.PickSaved
; Purpose:    Take a saved color. SaveColor replaces it then.
; Arguments:  Arg1: Index, 0 to 15.
; Return:     Nothing.

Method NeoColorPanel.PickSaved, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  mov [xsi].dNextSaved, eax
  mov xcx, [xsi].pSaved
  mov eax, [xcx + 4*xax]
  OCall xsi.SetColor, eax
  OCall xsi.Changed                                     ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.SaveColor
; Purpose:    Put the color into the next place of the saved colors.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorPanel.SaveColor, uses xsi
  SetObject xsi
  mov xdx, [xsi].pSaved
  .if xdx != NULL
    mov ecx, [xsi].dNextSaved
    mov eax, [xsi].Color
    mov [xdx + 4*xcx], eax
    inc ecx
    and ecx, NCP_SAVED_MAX - 1
    mov [xsi].dNextSaved, ecx
    OCall xsi.Invalidate
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.SetColor
; Purpose:    Set the color. The parent is not notified.
; Arguments:  Arg1: COLORREF.
; Return:     Nothing.

Method NeoColorPanel.SetColor, uses xbx xdi xsi, NewColor:COLORREF
  local sdRed:SDWORD, sdGreen:SDWORD, sdBlue:SDWORD, dLow:DWORD, dDelta:DWORD

  SetObject xsi
  mov eax, NewColor
  and eax, 0FFFFFFh
  .if eax != [xsi].Color
    mov [xsi].Color, eax
    movzx ecx, al
    movzx edx, ah
    shr eax, 16
    mov sdRed, ecx
    mov sdGreen, edx
    mov sdBlue, eax
    mov ebx, eax                                        ;ebx = largest, edi = smallest
    mov edi, eax
    .if ecx > ebx
      mov ebx, ecx
    .endif
    .if edx > ebx
      mov ebx, edx
    .endif
    .if ecx < edi
      mov edi, ecx
    .endif
    .if edx < edi
      mov edi, edx
    .endif
    mov [xsi].dVal, ebx
    mov eax, ebx
    sub eax, edi
    mov dDelta, eax
    .if ebx != 0                                        ;Black keeps saturation and hue
      mov [xsi].dSat, $32($invoke(MulDiv, dDelta, 255, ebx))
      .if dDelta != 0                                   ;Gray keeps the hue
        .if ebx == sdRed
          mov eax, sdGreen
          sub eax, sdBlue
          xor edi, edi
        .elseif ebx == sdGreen
          mov eax, sdBlue
          sub eax, sdRed
          mov edi, 510
        .else
          mov eax, sdRed
          sub eax, sdGreen
          mov edi, 1020
        .endif
        mov ebx, eax
        invoke MulDiv, ebx, 255, dDelta
        add eax, edi
        .if SDWORD ptr eax < 0
          add eax, NCP_HUE_MAX
        .endif
        mov [xsi].dHue, eax
      .endif
    .endif
    OCall xsi.Invalidate
    OCall xsi.NotifyAccess
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.SwapColor
; Purpose:    Convert a COLORREF to a pixel or back. pSelf is not used.
; Arguments:  Arg1: COLORREF 00BBGGRR or pixel 00RRGGBB.
; Return:     eax = The other one.

Method NeoColorPanel.SwapColor,, NewColor:COLORREF
  mov eax, NewColor
  bswap eax
  shr eax, 8
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.UpdateColor
; Purpose:    Calculate the color from hue, saturation and brightness.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorPanel.UpdateColor, uses xbx xdi xsi
  SetObject xsi
  OCall xsi.HueToPixel, [xsi].dHue
  mov ebx, eax
  xor edi, edi
  mov ecx, 3                                            ;Blue, green, red
  .while ecx != 0
    ;value*(65025 - saturation*(255 - pure))/65025
    movzx eax, bl
    neg eax
    add eax, 255
    mul [xsi].dSat
    neg eax
    add eax, 65025
    mul [xsi].dVal
    add eax, 32512
    xor edx, edx
    push xcx
    mov ecx, 65025
    div ecx
    pop xcx
    shl edi, 8
    or edi, eax
    shr ebx, 8
    dec ecx
  .endw
  mov [xsi].Color, edi                                  ;Blue is the highest byte of a COLORREF
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoColorPanel.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoColorPanelClass, $MethodAddr(NeoColorPanel.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoColorPanel.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoColorPanel.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoColorPanelID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
