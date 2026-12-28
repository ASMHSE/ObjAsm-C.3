; ==================================================================================================
; Title:      NeoDockBar.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDockBar objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDockBarClass, "OAC_NeoDockBar"
else
  externdef szNeoDockBarClass:CHR                       ;Defined in the object library
endif

;Messages to the dock, wParam = window HANDLE of the label. Only for NeoDock
NDBM_OPEN             equ   WM_USER + 50                ;Open or close the hidden pane
NDBM_MENU             equ   WM_USER + 51                ;Show the menu, lParam = screen position

NEO_DBAR_TEXT         equ   64

NEO_DBAR_ITEM struct
  hWindow     HWND      ?
  Rct         RECT      <>
  cText       CHR       NEO_DBAR_TEXT dup(?)
NEO_DBAR_ITEM ends
PNEO_DBAR_ITEM typedef ptr NEO_DBAR_ITEM

; --------------------------------------------------------------------------------------------------
; Object:     NeoDockBar
; Purpose:    Implement the bar at a side of a NeoDock with a label for each window that is hidden
;             there.
;             Only for NeoDock.
; Notes:      - At the left and right side the text runs from top to bottom.
;             - Keyboard: Tab goes to the bar, the arrow keys to a label, Space or Enter opens it.
;             Shift+F10
;               shows the menu.

Object NeoDockBar, NeoDockBarID, NeoControl
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Layout
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     AddLabel,       HWND, PSTRING
  VirtualMethod     Clear
  VirtualMethod     SetOpen,        HWND

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  RedefineMethod    OnContextMenu,  WPARAM, LPARAM
  RedefineMethod    OnCreate,       WPARAM, LPARAM

  Embed             Labels,         DataCollection      ;NEO_DBAR_ITEM
  DefineVariable    dSide,          DWORD,      NDKW_LEFT
  DefineVariable    dCurrent,       DWORD,      0       ;Label for the keyboard
  DefineVariable    hOpen,          HWND,       0       ;The window of this label is open

  RedefineVariable  pClassName,     offset szNeoDockBarClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NDB_PADDING           equ   12                          ;Before and behind a text at 96 DPI
NDB_SPACE             equ   6                           ;Above and below it
NDB_LINE              equ   3                           ;Accent line of the open label

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.AddLabel
; Purpose:    Add a label at the end.
; Arguments:  Arg1: Window HANDLE of its content.
;             Arg2: -> Text.
; Return:     Nothing. Call Layout after the last one.


Method NeoDockBar.AddLabel, uses xbx xsi, hWindow:HWND, pText:PSTRING
  SetObject xsi
  MemAlloc sizeof(NEO_DBAR_ITEM), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    m2m [xbx].NEO_DBAR_ITEM.hWindow, hWindow, xax
    invoke StrCCopy, addr [xbx].NEO_DBAR_ITEM.cText, pText, NEO_DBAR_TEXT - 1
    OCall [xsi].Labels::DataCollection.Insert, xbx
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.Clear
; Purpose:    Remove all labels.
; Arguments:  None.
; Return:     Nothing.


Method NeoDockBar.Clear
  SetObject xcx
  OCall [xcx].Labels::DataCollection.DisposeAll
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_INVOKE.
;             Arg2: Label from 1 on.
; Return:     eax = NAR_OK or NAR_INVALID.


Method NeoDockBar.DoAccess,, dAction:DWORD, sdValue:SDWORD
  SetObject xcx
  mov edx, sdValue
  mov eax, NAR_INVALID
  .if dAction == NAX_INVOKE && edx != 0
    OCall xcx.PartRelease, edx, TRUE                    ;It can destroy the object
    mov eax, NAR_OK
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.


Method NeoDockBar.Done, uses xsi
  SetObject xsi
  OCall [xsi].Labels::DataCollection.Done
  ACall xsi.Done
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.


Method NeoDockBar.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:PNEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  mov [xbx].dType, UIA_ToolBarControlTypeId
  m2m [xbx].dParts, [xsi].Labels.dCount, eax
  mov edi, [xbx].dPart
  mov ecx, [xsi].dCurrent
  inc ecx
  .if edi == 0
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT
    mov [xbx].sdValue, ecx
    BitClr [xbx].dFlags, NAF_FOCUSED                    ;The label has it
  .else
    mov [xbx].dType, UIA_ButtonControlTypeId
    mov [xbx].dPatterns, NAP_INVOKE
    .if edi != ecx
      BitClr [xbx].dFlags, NAF_FOCUSED
    .endif
    dec edi
    OCall [xsi].Labels::DataCollection.ItemAt, edi
    .if xax != NULL
      mov xdi, xax
      CloneRect [xbx].Bounds, [xdi].NEO_DBAR_ITEM.Rct, xax
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, addr [xdi].NEO_DBAR_ITEM.cText
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.GetIdealSize
; Purpose:    Return the thickness of the bar.
; Arguments:  Arg1: -> POINT that receives it in x and y.
; Return:     Nothing.


Method NeoDockBar.GetIdealSize, uses xbx xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC, sdSmall:SDWORD

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, $32($OCall(xsi.Scale, 2*NDB_SPACE))
  add ebx, TM.tmHeight
  mov eax, NEO_TARGET_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NEO_TARGET_TOUCH
  .endif
  mov sdSmall, $32($OCall(xsi.Scale, eax))
  .if SDWORD ptr ebx < sdSmall
    mov ebx, sdSmall
  .endif
  mov xax, pSize
  mov [xax].POINT.x, ebx
  mov [xax].POINT.y, ebx
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.Layout
; Purpose:    Arrange the labels one after the other.
; Arguments:  None.
; Return:     Nothing.


Method NeoDockBar.Layout, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, CRect:RECT, TextSize:POINT, sdPos:SDWORD, sdPadding:SDWORD, dLength:DWORD

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr CRect
  mov sdPadding, $32($OCall(xsi.Scale, 2*NDB_PADDING))
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  m2z sdPos
  xor ebx, ebx
  .while ebx < [xsi].Labels.dCount
    mov xdi, $OCall([xsi].Labels::DataCollection.ItemAt, ebx)
    mov dLength, $32($invoke(StrLength, addr [xdi].NEO_DBAR_ITEM.cText))
    invoke GetTextExtentPoint32, hDC, addr [xdi].NEO_DBAR_ITEM.cText, dLength, addr TextSize
    CloneRect [xdi].NEO_DBAR_ITEM.Rct, CRect, xax
    mov eax, TextSize.x
    add eax, sdPadding
    mov ecx, sdPos
    add sdPos, eax
    add eax, ecx
    .if [xsi].dSide == NDKW_LEFT || [xsi].dSide == NDKW_RIGHT
      mov [xdi].NEO_DBAR_ITEM.Rct.top, ecx
      mov [xdi].NEO_DBAR_ITEM.Rct.bottom, eax
    .else
      mov [xdi].NEO_DBAR_ITEM.Rct.left, ecx
      mov [xdi].NEO_DBAR_ITEM.Rct.right, eax
    .endif
    inc ebx
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov eax, [xsi].Labels.dCount
  .if [xsi].dCurrent >= eax
    m2z [xsi].dCurrent
  .endif
  OCall xsi.Invalidate
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockBar.OnContextMenu, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if DWORD ptr lParam == -1                            ;Keyboard: at the end of the label
    OCall [xsi].Labels::DataCollection.ItemAt, [xsi].dCurrent
    mov xbx, xax
    .if xbx != NULL
      m2m Pnt.x, [xbx].NEO_DBAR_ITEM.Rct.right, eax
      m2m Pnt.y, [xbx].NEO_DBAR_ITEM.Rct.top, eax
      invoke ClientToScreen, [xsi].hWnd, addr Pnt
    .endif
  .else
    PntS2Pnt Pnt, lParam
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    xor ebx, ebx
    .if eax != NEO_PART_NONE
      dec eax
      mov [xsi].dCurrent, eax
      OCall [xsi].Labels::DataCollection.ItemAt, eax
      mov xbx, xax
    .endif
    PntS2Pnt Pnt, lParam
  .endif
  .if xbx != NULL
    mov xbx, [xbx].NEO_DBAR_ITEM.hWindow
    mov eax, Pnt.y
    shl eax, 16
    movzx ecx, WORD ptr Pnt.x
    or eax, ecx
    mov Pnt.x, eax
    invoke GetParent, [xsi].hWnd
    mov xcx, xax
    invoke SendMessage, xcx, NDBM_MENU, xbx, Pnt.x      ;It can destroy the object
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockBar.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Labels::DataCollection.Init, xsi, 4, 4, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Keys that the control wants.


Method NeoDockBar.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
  mov xdx, lParam
  .if xdx != NULL && [xdx].MSG.message == WM_KEYDOWN && [xdx].MSG.wParam == VK_RETURN
    or eax, DLGC_WANTMESSAGE
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoDockBar.OnKeyDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  mov ebx, [xsi].dCurrent
  .if eax == VK_RETURN || eax == VK_SPACE
    .if ebx < [xsi].Labels.dCount
      inc ebx
      OCall xsi.PartRelease, ebx, TRUE                  ;It can destroy the object
    .endif
    xor eax, eax
    ExitMethod
  .elseif eax == VK_LEFT || eax == VK_UP
    .if ebx != 0
      dec ebx
    .endif
  .elseif eax == VK_RIGHT || eax == VK_DOWN
    inc ebx
  .elseif eax == VK_HOME
    xor ebx, ebx
  .elseif eax == VK_END
    mov ebx, [xsi].Labels.dCount
    dec ebx
  .endif
  .if ebx != [xsi].dCurrent && ebx < [xsi].Labels.dCount
    mov [xsi].dCurrent, ebx
    OCall xsi.Invalidate
    OCall xsi.NotifyAccess
  .endif
  xor eax, eax
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.Paint
; Purpose:    Paint the labels.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.


Method NeoDockBar.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Line:RECT, hPrevFont:HFONT, hTurned:HFONT, LogFnt:LOGFONT, dClr:COLORREF, dClrText:DWORD
  local sdThick:SDWORD, sdPadding:SDWORD, sdSpace:SDWORD, dLength:DWORD, TM:TEXTMETRIC

  SetObject xsi
  mov sdPadding, $32($OCall(xsi.Scale, NDB_PADDING))
  mov sdSpace, $32($OCall(xsi.Scale, 2))
  mov hTurned, $OCall(xsi.OnGetFont, 0, 0)
  invoke GetObject, hTurned, sizeof(LOGFONT), addr LogFnt
  .if [xsi].dSide == NDKW_LEFT || [xsi].dSide == NDKW_RIGHT
    mov LogFnt.lfEscapement, 2700
    mov LogFnt.lfOrientation, 2700
    mov LogFnt.lfOutPrecision, OUT_TT_ONLY_PRECIS       ;Others can't be turned
  .endif
  mov hTurned, $invoke(CreateFontIndirect, addr LogFnt)
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, hTurned)
  invoke GetTextMetrics, [xsi].Canvas.hDC, addr TM
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor ebx, ebx
  .while ebx < [xsi].Labels.dCount
    mov xdi, $OCall([xsi].Labels::DataCollection.ItemAt, ebx)
    inc ebx
    mov dClrText, NTC_WINDOWTEXT
    .if ebx == [xsi].dHotPart || ebx == [xsi].dPressedPart
      CloneRect Rct, [xdi].NEO_DBAR_ITEM.Rct, xax
      mov eax, sdSpace
      neg eax
      GrowRect Rct, eax
      mov dClr, $32($OCall(xsi.GetColor, NTC_FACE_HOT))
      mov sdThick, $32($OCall(xsi.Scale, NEO_RADIUS))
      OCall xsi.FillBox, addr Rct, sdThick, dClr
      mov dClrText, NTC_TEXT_HOT
    .endif
    lea ecx, [ebx - 1]
    .if ecx == [xsi].dCurrent
      mov eax, [xsi].dCtlState
      and eax, NEOS_FOCUSED or NEOS_HIDEFOCUS
      .if eax == NEOS_FOCUSED
        mov dClrText, NTC_WINDOWTEXT
        CloneRect Rct, [xdi].NEO_DBAR_ITEM.Rct, xax
        mov eax, sdSpace
        neg eax
        GrowRect Rct, eax
        OCall xsi.PaintFocus, addr Rct
      .endif
    .endif

    ;Line at the side of the window: accent color if it is open
    mov dClr, NTC_BORDER_DISABLED
    mov xax, [xdi].NEO_DBAR_ITEM.hWindow
    .if xax == [xsi].hOpen
      mov dClr, NTC_ACCENT
    .endif
    mov dClr, $32($OCall(xsi.GetColor, dClr))
    mov sdThick, $32($OCall(xsi.Scale, NDB_LINE))
    CloneRect Line, [xdi].NEO_DBAR_ITEM.Rct, xax
    mov eax, sdSpace
    .if [xsi].dSide == NDKW_LEFT || [xsi].dSide == NDKW_RIGHT
      add Line.top, eax
      sub Line.bottom, eax
    .else
      add Line.left, eax
      sub Line.right, eax
    .endif
    mov ecx, sdThick
    .if [xsi].dSide == NDKW_LEFT
      add ecx, Line.left
      mov Line.right, ecx
    .elseif [xsi].dSide == NDKW_RIGHT
      neg ecx
      add ecx, Line.right
      mov Line.left, ecx
    .elseif [xsi].dSide == NDKW_TOP
      add ecx, Line.top
      mov Line.bottom, ecx
    .else
      neg ecx
      add ecx, Line.bottom
      mov Line.top, ecx
    .endif
    OCall xsi.FillBox, addr Line, 0, dClr

    ;Text, in the middle of the thickness
    mov dClr, $32($OCall(xsi.GetColor, dClrText))
    invoke SetTextColor, [xsi].Canvas.hDC, dClr
    mov dLength, $32($invoke(StrLength, addr [xdi].NEO_DBAR_ITEM.cText))
    CloneRect Rct, [xdi].NEO_DBAR_ITEM.Rct, xax
    .if [xsi].dSide == NDKW_LEFT || [xsi].dSide == NDKW_RIGHT
      ;Turned: the upper side of the letters is at the right
      mov eax, Rct.left
      add eax, Rct.right
      add eax, TM.tmHeight
      sar eax, 1
      mov Rct.left, eax
      mov eax, sdPadding
      add Rct.top, eax
    .else
      mov eax, Rct.top
      add eax, Rct.bottom
      sub eax, TM.tmHeight
      sar eax, 1
      mov Rct.top, eax
      mov eax, sdPadding
      add Rct.left, eax
    .endif
    invoke TextOut, [xsi].Canvas.hDC, Rct.left, Rct.top, addr [xdi].NEO_DBAR_ITEM.cText, dLength
    invoke GdiFlush
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke DeleteObject, hTurned
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.PartAt
; Purpose:    Return the label at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Label from 1 on or NEO_PART_NONE.


Method NeoDockBar.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Labels.dCount
    OCall [xsi].Labels::DataCollection.ItemAt, ebx
    inc ebx
    lea xdx, [xax].NEO_DBAR_ITEM.Rct
    DCall NULL::NeoDockMark.IsInside, xdx, sdX, sdY
    .if eax != FALSE
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  mov eax, NEO_PART_NONE
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.PartRelease
; Purpose:    A label was clicked.
; Arguments:  Arg1: Label from 1 on.
;             Arg2: TRUE if the mouse is still over it.
; Return:     Nothing. The object can be destroyed.


Method NeoDockBar.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if dInside != FALSE
    mov eax, dPart
    dec eax
    mov [xsi].dCurrent, eax
    OCall [xsi].Labels::DataCollection.ItemAt, eax
    .if xax != NULL
      mov xbx, [xax].NEO_DBAR_ITEM.hWindow
      invoke GetParent, [xsi].hWnd
      mov xcx, xax
      invoke SendMessage, xcx, NDBM_OPEN, xbx, 0        ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.SetOpen
; Purpose:    Show which window is open.
; Arguments:  Arg1: Window HANDLE or 0.
; Return:     Nothing.


Method NeoDockBar.SetOpen,, hWindow:HWND
  SetObject xcx
  mov xax, hWindow
  .if xax != [xcx].hOpen
    mov [xcx].hOpen, xax
    OCall xcx.Invalidate
  .endif
MethodEnd


; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDockBar.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDockBarClass, $MethodAddr(NeoDockBar.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDockBar.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoDockBar.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDockBarID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
