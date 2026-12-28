; ==================================================================================================
; Title:      NeoSegments.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoSegments objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoSegmentsClass, "OAC_NeoSegments"
else
  externdef szNeoSegmentsClass:CHR                      ;Defined in the object library
endif

DEF_NEOSEGMENTS       textequ <DEF_NEOCONTROL>

;Styles
NSGS_FIT              equ   1                           ;Longer texts get more width

;Messages
NSGM_ADD              equ   WM_USER + 270               ;wParam = value, lParam -> text. Return: index
NSGM_RESET            equ   WM_USER + 271               ;Remove all segments
NSGM_GETCOUNT         equ   WM_USER + 272
NSGM_GETCURSEL        equ   WM_USER + 273               ;Return: index or NEO_NOITEM
NSGM_SETCURSEL        equ   WM_USER + 274               ;wParam = index or NEO_NOITEM, not notified
NSGM_GETDATA          equ   WM_USER + 275               ;wParam = index. Return: value

;Notification with WM_COMMAND
NSGN_SELCHANGE        equ   1                           ;The user has chosen another segment


; --------------------------------------------------------------------------------------------------
; Object:     NeoSegments
; Purpose:    Implement a segmented choice: a few options side by side, one of them is chosen.
; Notes:      - It takes the place of a small group of radio buttons, e.g. "Day|Week|Month".
;             - The window text has the texts of all segments, separated by |. WM_SETTEXT sets new
;             ones, the first
;               one is chosen then. NSGM_ADD adds one with a value.
;             - The parent gets WM_COMMAND with NSGN_SELCHANGE.
;             - The segments fill the control. All have the same width, with NSGS_FIT it depends on
;             the text.
;             - Keyboard: arrows, Home, End. A NeoLabel before it is its name for screen readers.
;             - Dialog resource: CONTROL "Day|Week|Month", ID, "OAC_NeoSegments", WS_TABSTOP, x, y,
;             w, h

Object NeoSegments, NeoSegmentsID, NeoItems
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    GetItemRect,    DWORD, PRECT
  RedefineMethod    Layout
  RedefineMethod    NotifyParent
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnSetFont,      WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     SetItems,       PSTRING
  VirtualMethod     UpdateText

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnSegAdd,       NSGM_ADD
  VirtualEvent      OnSegCount,     NSGM_GETCOUNT
  VirtualEvent      OnSegGetData,   NSGM_GETDATA
  VirtualEvent      OnSegGetSel,    NSGM_GETCURSEL
  VirtualEvent      OnSegReset,     NSGM_RESET
  VirtualEvent      OnSegSetSel,    NSGM_SETCURSEL

  RedefineVariable  pClassName,     offset szNeoSegmentsClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NSG_RING              equ   3                           ;Metrics at 96 DPI: space for the focus ring
NSG_PADDING           equ   14                          ;Space beside the text
NSG_MARGIN            equ   2                           ;Between the border and the chosen segment

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.GetIdealSize
; Purpose:    Return the size that shows all texts completely.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoSegments.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local sdWidest:SDWORD, dIndex:DWORD

  SetObject xsi
  mov xbx, pSize
  OCall xsi.Layout
  m2z sdWidest
  xor edi, edi
  .ColForEach [xsi].Items, dIndex
    mov eax, [xax].NEO_ITEM.sdSize
    add edi, eax
    .if SDWORD ptr eax > sdWidest
      mov sdWidest, eax
    .endif
  .ColNext
  .ifBitClr [xsi].dStyle, NSGS_FIT
    mov eax, [xsi].Items.dCount
    mul sdWidest
    mov edi, eax
  .endif
  OCall xsi.Scale, 2*NSG_RING
  add eax, edi
  mov [xbx].POINT.x, eax
  mov eax, NEO_TARGET_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_TARGET_TOUCH
  .endif
  mov [xbx].POINT.y, $32($OCall(xsi.Scale, eax))
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.GetItemRect
; Purpose:    Return the area of a segment.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the segment exists.

Method NeoSegments.GetItemRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local sdRing:SDWORD, sdWidth:SDWORD, sdTotal:SDWORD, sdFrom:SDWORD, sdTo:SDWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetItem, dIndex
  .if xax == NULL
    invoke MemZero, xbx, sizeof(RECT)
    xor eax, eax
    ExitMethod
  .endif
  mov xdi, xax
  invoke GetClientRect, [xsi].hWnd, xbx
  mov sdRing, $32($OCall(xsi.Scale, NSG_RING))
  add [xbx].RECT.top, eax
  sub [xbx].RECT.bottom, eax
  mov ecx, [xbx].RECT.right
  sub ecx, eax
  sub ecx, eax
  mov sdWidth, ecx
  .ifBitSet [xsi].dStyle, NSGS_FIT
    m2m sdFrom, [xdi].NEO_ITEM.sdPos, eax
    add eax, [xdi].NEO_ITEM.sdSize
    mov sdTo, eax
    ;The last segment gives the width of all
    mov eax, [xsi].Items.dCount
    dec eax
    OCall xsi.GetItem, eax
    mov ecx, [xax].NEO_ITEM.sdPos
    add ecx, [xax].NEO_ITEM.sdSize
    mov sdTotal, ecx
  .else
    mov eax, dIndex
    mov sdFrom, eax
    inc eax
    mov sdTo, eax
    m2m sdTotal, [xsi].Items.dCount, eax
  .endif
  invoke MulDiv, sdFrom, sdWidth, sdTotal
  add eax, sdRing
  mov [xbx].RECT.left, eax
  invoke MulDiv, sdTo, sdWidth, sdTotal
  add eax, sdRing
  mov [xbx].RECT.right, eax
  mov eax, TRUE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.Layout
; Purpose:    Measure the texts.
; Arguments:  None.
; Return:     Nothing.

Method NeoSegments.Layout, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, sdPos:SDWORD, dPadding:DWORD, dIndex:DWORD
  local dLength:DWORD

  SetObject xsi
  mov dPadding, $32($OCall(xsi.Scale, 2*NSG_PADDING))
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  m2z sdPos
  .ColForEach [xsi].Items, dIndex
    mov xbx, xax
    lea xdi, [xbx + sizeof(NEO_ITEM)]
    mov dLength, $32($invoke(StrLength, xdi))
    invoke GetTextExtentPoint32, hDC, xdi, dLength, addr TextSize
    m2m [xbx].NEO_ITEM.sdPos, sdPos, eax
    mov eax, TextSize.x
    add eax, dPadding
    mov [xbx].NEO_ITEM.sdSize, eax
    add sdPos, eax
  .ColNext
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.NotifyParent
; Purpose:    The user has chosen another segment.
; Arguments:  None.
; Return:     Nothing.

Method NeoSegments.NotifyParent
  SetObject xcx
  OCall xcx.SendCommand, NSGN_SELCHANGE                 ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSegments.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dHostType, UIA_ListControlTypeId
  mov [xsi].dItemType, UIA_RadioButtonControlTypeId
  ACall xsi.OnCreate, wParam, lParam
  mov xax, lParam
  OCall xsi.SetItems, [xax].CREATESTRUCT.lpszName
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoSegments.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSegments.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edi, [xsi].Items.dCount
  .if edi != 0
    dec edi                                             ;Last segment
    mov ebx, [xsi].dCurSel
    mov eax, DWORD ptr wParam
    .if eax == VK_HOME
      xor ebx, ebx
    .elseif eax == VK_END
      mov ebx, edi
    .elseif eax == VK_LEFT || eax == VK_UP
      dec ebx
    .elseif eax == VK_RIGHT || eax == VK_DOWN
      inc ebx
    .elseif eax != VK_SPACE
      xor eax, eax
      ExitMethod
    .endif
    sMax ebx, 0, ebx
    sMin ebx, edi, ebx
    OCall xsi.Select, ebx                               ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSegAdd
; Purpose:    Event procedure for NSGM_ADD message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or NEO_NOITEM.

Method NeoSegments.OnSegAdd, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($OCall(xsi.InsertItem, -1, PSTRING ptr lParam, wParam))
  OCall xsi.UpdateText
  mov eax, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSegCount
; Purpose:    Event procedure for NSGM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of segments.

Method NeoSegments.OnSegCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Items.dCount
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSegGetData
; Purpose:    Event procedure for NSGM_GETDATA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value of the segment.

Method NeoSegments.OnSegGetData,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItem, DWORD ptr wParam
  .if xax != NULL
    mov xax, [xax].NEO_ITEM.xData
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSegGetSel
; Purpose:    Event procedure for NSGM_GETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or NEO_NOITEM.

Method NeoSegments.OnSegGetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCurSel
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSegReset
; Purpose:    Event procedure for NSGM_RESET message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSegments.OnSegReset, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.ResetItems
  OCall xsi.UpdateText
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSegSetSel
; Purpose:    Event procedure for NSGM_SETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or NEO_NOITEM.

Method NeoSegments.OnSegSetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.SetCurSel, DWORD ptr wParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoSegments.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.Layout
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSegments.OnSetText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $ACall(xsi.OnSetText, wParam, lParam)
  OCall xsi.SetItems, PSTRING ptr lParam
  mov xax, xbx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.Paint
; Purpose:    Paint the segments.
; Arguments:  Arg1: -> Work RECT.
; Return:     Nothing.

Method NeoSegments.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Box:RECT, hPrevFont:HFONT, dClrText:DWORD, dClrFace:DWORD, dRadius:DWORD, dPixel:DWORD

  SetObject xsi
  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.PaintFocus, xbx

  ;Border and face
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NSG_RING))
  GrowRect Rct, ebx
  mov eax, NTC_BORDER
  mov edi, NTC_FACE
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_BORDER_DISABLED
    mov edi, NTC_FACE_DISABLED
  .endif
  OCall xsi.GetFrameColor, eax
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  OCall xsi.GetColor, edi
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.FillBox, addr Rct, ebx, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN

  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItemRect, ebx, addr Box
    mov dClrText, NTC_TEXT
    mov dClrFace, -1
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov dClrText, NTC_TEXT_DISABLED
      .if ebx == [xsi].dCurSel
        mov dClrFace, NTC_BORDER_DISABLED
      .endif
    .elseif ebx == [xsi].dCurSel
      mov dClrText, NTC_ACCENT_TEXT
      mov dClrFace, NTC_ACCENT
    .else
      lea eax, [ebx + 1]
      .if eax == [xsi].dHotPart
        mov dClrText, NTC_TEXT_HOT
        mov dClrFace, NTC_FACE_HOT
      .endif
    .endif

    ;Line between two segments without a face
    lea eax, [ebx - 1]
    .if ebx != 0 && ebx != [xsi].dCurSel && eax != [xsi].dCurSel
      CloneRect Rct, Box, xax
      mov edi, $32($OCall(xsi.Scale, 6))
      add Rct.top, edi
      sub Rct.bottom, edi
      mov eax, Rct.left
      add eax, dPixel
      mov Rct.right, eax
      OCall xsi.GetColor, NTC_BORDER_DISABLED
      OCall xsi.FillBox, addr Rct, 0, eax
    .endif

    CloneRect Rct, Box, xax
    mov edi, $32($OCall(xsi.Scale, -NSG_MARGIN))
    sub edi, dPixel
    GrowRect Rct, edi
    .if dClrFace != -1
      OCall xsi.GetColor, dClrFace
      mov edi, dRadius
      sub edi, dPixel
      OCall xsi.FillBox, addr Rct, edi, eax
    .endif
    OCall xsi.GetColor, dClrText
    invoke SetTextColor, [xsi].Canvas.hDC, eax
    OCall xsi.GetItem, ebx
    lea xdi, [xax + sizeof(NEO_ITEM)]
    invoke DrawText, [xsi].Canvas.hDC, xdi, -1, addr Rct, \
                     DT_SINGLELINE or DT_CENTER or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
    invoke GdiFlush
    inc ebx
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.PartAt
; Purpose:    Return the segment at a position.
; Arguments:  Arg1: X in client coordinates.
;             Arg2: Y in client coordinates.
; Return:     eax = Index + 1 or NEO_PART_NONE.

Method NeoSegments.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Box:RECT

  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItemRect, ebx, addr Box
    inc ebx
    mov eax, sdX
    mov ecx, sdY
    .if SDWORD ptr eax >= Box.left && SDWORD ptr eax < Box.right && \
        SDWORD ptr ecx >= Box.top && SDWORD ptr ecx < Box.bottom
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.PartPress
; Purpose:    A segment was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X in client coordinates.
;             Arg3: Y in client coordinates.
; Return:     Nothing.

Method NeoSegments.PartPress,, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xcx
  mov eax, dPart
  dec eax
  OCall xcx.Select, eax                                 ;Last call, it can destroy the object
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.SetItems
; Purpose:    Replace all segments and choose the first one.
; Arguments:  Arg1: -> Texts separated by 
; Return:     , or NULL.

Method NeoSegments.SetItems, uses xbx xdi xsi, pTexts:PSTRING
  local pCopy:PSTRING, dEnd:DWORD

  SetObject xsi
  OCall xsi.ResetItems
  .if pTexts != NULL
    mov pCopy, $invoke(StrNew, pTexts)
    .if xax != NULL
      mov xbx, xax
      m2z dEnd
      .while dEnd == FALSE && CHR ptr [xbx] != 0
        mov xdi, xbx
        .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != '|'
          add xbx, sizeof(CHR)
        .endw
        .if CHR ptr [xbx] == 0
          inc dEnd
        .endif
        mov CHR ptr [xbx], 0
        add xbx, sizeof(CHR)
        OCall xsi.InsertItem, -1, xdi, 0
      .endw
      invoke StrDispose, pCopy
      .if [xsi].Items.dCount != 0
        OCall xsi.SetCurSel, 0
      .endif
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.UpdateText
; Purpose:    Set the window text to the texts of all segments, separated by a vertical bar.
; Arguments:  None.
; Return:     Nothing.

Method NeoSegments.UpdateText, uses xbx xdi xsi
  local pBuffer:PSTRING

  SetObject xsi
  mov edi, 1
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItem, ebx
    invoke StrLength, addr [xax + sizeof(NEO_ITEM)]
    lea edi, [edi + eax + 1]
    inc ebx
  .endw
  lea eax, [sizeof(CHR)*edi]
  MemAlloc eax, MEM_INIT_ZERO
  mov pBuffer, xax
  .if xax != NULL
    xor ebx, ebx
    .while ebx < [xsi].Items.dCount
      .if ebx != 0
        invoke StrCat, pBuffer, $OfsCStr("|")
      .endif
      mov xdi, $OCall(xsi.GetItem, ebx)
      invoke StrCat, pBuffer, addr [xdi + sizeof(NEO_ITEM)]
      inc ebx
    .endw
    DCall xsi::NeoControl.OnSetText, 0, pBuffer         ;Not the own one, it sets new segments
    MemFree pBuffer
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoSegments.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoSegmentsClass, $MethodAddr(NeoSegments.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoSegments.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoSegments.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoSegmentsID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
