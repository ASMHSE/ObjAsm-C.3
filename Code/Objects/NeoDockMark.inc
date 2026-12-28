; ==================================================================================================
; Title:      NeoDockMark.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDockMark objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDockMarkClass, "OAC_NeoDockMark"
else
  externdef szNeoDockMarkClass:CHR                      ;Defined in the object library
endif

;Where a window goes
NDKW_TAB              equ   0                           ;As a tab into the pane
NDKW_LEFT             equ   1                           ;Into a new pane beside it
NDKW_TOP              equ   2
NDKW_RIGHT            equ   3
NDKW_BOTTOM           equ   4
NDKW_FLOAT            equ   5                           ;Into a floating window

;Kinds, dKind
NDMK_AREA             equ   0                           ;Translucent area
NDMK_MARKERS          equ   1                           ;Cross with the markers
NDMK_LABEL            equ   2                           ;Text of the dragged tab

NDM_CELL              equ   40                          ;Size of a marker with its space at 96 DPI


; --------------------------------------------------------------------------------------------------
; Object:     NeoDockMark
; Purpose:    Implement the marks that NeoDock shows while a tab is dragged. Only for NeoDock.
; Notes:      - They are windows without focus above everything. The mouse goes through.

Object NeoDockMark, NeoDockMarkID, NeoControl
  RedefineMethod    GetIdealSize,   PPOINT
  VirtualMethod     HitTest5,       SDWORD, SDWORD
  StaticMethod      IsInside,       PRECT, SDWORD, SDWORD
  RedefineMethod    Paint,          PRECT
  VirtualMethod     Place,          SDWORD, SDWORD, SDWORD, SDWORD
  VirtualMethod     SetHot,         DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnMouseActivate, WM_MOUSEACTIVATE
  RedefineMethod    OnNcHitTest,    WPARAM, LPARAM

  Private
  StaticMethod      GetCell,        DWORD, PRECT
  StaticMethod      SetShape
  PrivateEnd

  DefineVariable    dKind,          DWORD,      NDMK_AREA
  DefineVariable    dHot,           DWORD,      -1      ;Marker under the mouse, NDKW_xxx
  DefineVariable    dShapeDpi,      DWORD,      0       ;The window has the shape for this DPI

  RedefineVariable  pClassName,     offset szNeoDockMarkClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
align 4
;Column and row of the markers: tab, left, top, right, bottom
NeoDockCells          BYTE  1, 1,  0, 1,  1, 0,  2, 1,  1, 2

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.GetCell
; Purpose:    Return the area of a marker.
; Arguments:  Arg1: NDKW_xxx.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoDockMark.GetCell, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local sdCell:SDWORD, sdSpace:SDWORD

  SetObject xsi
  mov sdCell, $32($OCall(xsi.Scale, NDM_CELL))
  mov sdSpace, $32($OCall(xsi.Scale, 2))
  mov xdi, pRect
  lea xbx, NeoDockCells
  mov eax, dIndex
  add eax, eax
  add xbx, xax
  movzx eax, BYTE ptr [xbx]
  imul eax, sdCell
  mov ecx, eax
  add ecx, sdCell
  add eax, sdSpace
  sub ecx, sdSpace
  mov [xdi].RECT.left, eax
  mov [xdi].RECT.right, ecx
  movzx eax, BYTE ptr [xbx + 1]
  imul eax, sdCell
  mov ecx, eax
  add ecx, sdCell
  add eax, sdSpace
  sub ecx, sdSpace
  mov [xdi].RECT.top, eax
  mov [xdi].RECT.bottom, ecx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.GetIdealSize
; Purpose:    Return the size of the cross or of the text.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoDockMark.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  .if [xsi].dKind == NDMK_LABEL
    OCall xsi.GetLabelSize, xbx
    mov edi, $32($OCall(xsi.Scale, 12))
    add [xbx].POINT.x, edi
    add [xbx].POINT.x, edi
    add [xbx].POINT.y, edi
  .else
    OCall xsi.Scale, NDM_CELL
    lea eax, [eax + 2*eax]
    mov [xbx].POINT.x, eax
    mov [xbx].POINT.y, eax
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.HitTest5
; Purpose:    Return the marker at a position.
; Arguments:  Arg1: X position in screen coordinates.
;             Arg2: Y position in screen coordinates.
; Return:     eax = NDKW_xxx or -1.

Method NeoDockMark.HitTest5, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Pnt:POINT, Rct:RECT

  SetObject xsi
  m2m Pnt.x, sdX, eax
  m2m Pnt.y, sdY, eax
  invoke ScreenToClient, [xsi].hWnd, addr Pnt
  xor ebx, ebx
  .while ebx < 5
    OCall xsi.GetCell, ebx, addr Rct
    DCall NULL::NeoDockMark.IsInside, addr Rct, Pnt.x, Pnt.y
    .if eax != FALSE
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.IsInside
; Purpose:    Check if a position is inside of an area.
; Arguments:  Arg1: -> RECT.
;             Arg2: X position.
;             Arg3: Y position.
; Return:     eax = TRUE or FALSE.

Method NeoDockMark.IsInside,, pRect:PRECT, sdX:SDWORD, sdY:SDWORD
  mov xcx, pRect
  mov edx, sdX
  xor eax, eax
  .if SDWORD ptr edx >= [xcx].RECT.left && SDWORD ptr edx < [xcx].RECT.right
    mov edx, sdY
    .if SDWORD ptr edx >= [xcx].RECT.top && SDWORD ptr edx < [xcx].RECT.bottom
      inc eax
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.OnMouseActivate
; Purpose:    Event procedure for WM_MOUSEACTIVATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = MA_NOACTIVATE.

Method NeoDockMark.OnMouseActivate,, wParam:WPARAM, lParam:LPARAM
  mov eax, MA_NOACTIVATE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.OnNcHitTest
; Purpose:    Event procedure for WM_NCHITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = HTTRANSPARENT.

Method NeoDockMark.OnNcHitTest,, wParam:WPARAM, lParam:LPARAM
  mov xax, HTTRANSPARENT
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.Paint
; Purpose:    Paint the area, the markers or the text.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoDockMark.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Part:RECT, dClrLine:COLORREF, dClrFill:COLORREF, dClrText:COLORREF, sdPixel:SDWORD
  local sdHalf:SDWORD, dClrAccent:COLORREF

  SetObject xsi
  mov xbx, pRect
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov dClrAccent, $32($OCall(xsi.GetColor, NTC_ACCENT))
  .if [xsi].dKind == NDMK_AREA
    OCall xsi.FillBox, xbx, 0, dClrAccent
  .elseif [xsi].dKind == NDMK_LABEL
    mov dClrLine, $32($OCall(xsi.GetColor, NTC_ACCENT))
    mov dClrFill, $32($OCall(xsi.GetColor, NTC_WINDOW))
    mov dClrText, $32($OCall(xsi.GetColor, NTC_WINDOWTEXT))
    CloneRect Rct, RECT ptr [xbx], xax
    OCall xsi.FillBox, addr Rct, 0, dClrLine
    mov eax, sdPixel
    neg eax
    GrowRect Rct, eax
    OCall xsi.FillBox, addr Rct, 0, dClrFill
    OCall xsi.DrawLabel, addr Rct, dClrText, \
                         DT_SINGLELINE or DT_VCENTER or DT_CENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  .else
    xor edi, edi
    .while edi < 5
      OCall xsi.GetCell, edi, addr Rct
      mov dClrLine, $32($OCall(xsi.GetColor, NTC_BORDER))
      mov dClrFill, $32($OCall(xsi.GetColor, NTC_FACE))
      mov dClrText, $32($OCall(xsi.GetColor, NTC_TEXT))
      .if edi == [xsi].dHot
        m2m dClrLine, dClrAccent, eax
        mov dClrFill, eax
        mov dClrText, $32($OCall(xsi.GetColor, NTC_ACCENT_TEXT))
      .endif
      OCall xsi.FillBox, addr Rct, 0, dClrLine
      mov eax, sdPixel
      neg eax
      GrowRect Rct, eax
      OCall xsi.FillBox, addr Rct, 0, dClrFill

      ;A small window with the part that the tab will get
      OCall xsi.Scale, 7
      neg eax
      GrowRect Rct, eax
      OCall xsi.FillBox, addr Rct, 0, dClrText
      CloneRect Part, Rct, xax
      mov eax, sdPixel
      neg eax
      GrowRect Part, eax
      mov eax, Part.right
      sub eax, Part.left
      sar eax, 1
      mov sdHalf, eax
      .if edi == NDKW_LEFT
        add Part.left, eax
      .elseif edi == NDKW_RIGHT
        sub Part.right, eax
      .elseif edi == NDKW_TOP
        add Part.top, eax
      .elseif edi == NDKW_BOTTOM
        sub Part.bottom, eax
      .else
        mov eax, sdPixel
        shl eax, 2
        add Part.top, eax
      .endif
      OCall xsi.FillBox, addr Part, 0, dClrFill
      inc edi
    .endw
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.Place
; Purpose:    Show the window at a position, above the others.
; Arguments:  Arg1: X position in screen coordinates.
;             Arg2: Y position in screen coordinates.
;             Arg3: Width.
;             Arg4: Height.
; Return:     Nothing.

Method NeoDockMark.Place, uses xsi, sdX:SDWORD, sdY:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD
  SetObject xsi
  .if [xsi].dKind == NDMK_MARKERS
    OCall xsi.SetShape
  .endif
  invoke SetWindowPos, [xsi].hWnd, HWND_TOP, sdX, sdY, sdWidth, sdHeight, \
                       SWP_NOACTIVATE or SWP_SHOWWINDOW or SWP_NOOWNERZORDER
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.SetHot
; Purpose:    Show another marker as the chosen one.
; Arguments:  Arg1: NDKW_xxx or -1.
; Return:     Nothing.

Method NeoDockMark.SetHot,, dIndex:DWORD
  SetObject xcx
  mov eax, dIndex
  .if eax != [xcx].dHot
    mov [xcx].dHot, eax
    OCall xcx.Invalidate
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.SetShape
; Purpose:    Give the window the shape of the markers.
; Arguments:  None.
; Return:     Nothing.

Method NeoDockMark.SetShape, uses xbx xdi xsi
  local Rct:RECT, hRegion:HRGN

  SetObject xsi
  mov eax, [xsi].dDpi
  .if eax != [xsi].dShapeDpi
    mov [xsi].dShapeDpi, eax
    mov hRegion, $invoke(CreateRectRgn, 0, 0, 0, 0)
    xor edi, edi
    .while edi < 5
      OCall xsi.GetCell, edi, addr Rct
      mov xbx, $invoke(CreateRectRgnIndirect, addr Rct)
      invoke CombineRgn, hRegion, hRegion, xbx, RGN_OR
      invoke DeleteObject, xbx
      inc edi
    .endw
    invoke SetWindowRgn, [xsi].hWnd, hRegion, FALSE     ;Now it belongs to Windows
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDockMark.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDockMarkClass, $MethodAddr(NeoDockMark.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockMark.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoDockMark.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDockMarkID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
