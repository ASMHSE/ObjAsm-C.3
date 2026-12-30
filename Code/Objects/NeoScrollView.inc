; ==================================================================================================
; Title:      NeoScrollView.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoScrollView objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - ShapeBar added: the scrollbars no longer cover the rounded corners of the frame.
; ==================================================================================================


DEF_NEOSCROLLVIEW     textequ <DEF_NEOCONTROL>

NEO_CLR_DEFAULT       equ   0FF000000h                  ;CLR_DEFAULT, color of the theme
NEO_TEXT_MAX          equ   260                         ;Longest text of an item, with the zero
NEO_VIEW_RING         equ   3                           ;Space for the focus ring at 96 DPI
NEO_VIEW_PADDING      equ   6                           ;Space beside a text at 96 DPI
NEO_VIEW_CHECK        equ   18                          ;Size of a check box at 96 DPI

;Scrollbars that are not wanted (NeoScrollView.dNoBars)
NVB_NOVERT            equ   BIT00
NVB_NOHORZ            equ   BIT01

;State of a row (PaintBox, PaintCheck)
NVR_SELECTED          equ   BIT00
NVR_HOT               equ   BIT01
NVR_FOCUS             equ   BIT02                       ;Paint the focus frame

;Keys (GetModifiers)
NVK_SHIFT             equ   BIT00
NVK_CONTROL           equ   BIT01

;Comparison of SortItems: -> item 1, -> item 2, parameter. Returns eax < 0, 0 or > 0
PNeoCompareProc       typedef proto :POINTER, :POINTER, :POINTER

NEO_VIEW_SEARCH_LEN   equ   32

; --------------------------------------------------------------------------------------------------
; Object:     NeoScrollView
; Purpose:    Implement what controls with many rows have in common: scrollbars, frame, touch, search
;             by typing and a text control to change a text. Base of NeoListView and NeoTreeView.
; Notes:      - A descendant redefines GetRowCount, GetExtent and PaintRows, it is not a control itself.
;             - All rows have the same height. The vertical scrollbar counts rows, the horizontal one pixels.
;             - After a change of the content call Changed. Layout runs once before the next painting, so many
;               items can be inserted fast. Update does it at once.
;             - View is the area of the rows. Painting is clipped to it.

Object NeoScrollView, NeoScrollViewID, NeoControl
  RedefineMethod    Done
  VirtualMethod     Changed
  VirtualMethod     Update
  VirtualMethod     GetExtent
  VirtualMethod     GetHeadHeight
  VirtualMethod     GetFootHeight
  VirtualMethod     GetRowCount
  VirtualMethod     GetTextHeight
  VirtualMethod     GetTextWidth,     PSTRING
  VirtualMethod     GetRowHeight
  VirtualMethod     GetPageRows
  VirtualMethod     GetRowRect,       DWORD, PRECT
  VirtualMethod     GetModifiers
  RedefineMethod    Layout
  VirtualMethod     ShapeBar,         HWND, PRECT, DWORD, DWORD, DWORD
  VirtualMethod     Scrolled
  VirtualMethod     SetTopRow,        SDWORD
  VirtualMethod     SetLeft,          SDWORD
  VirtualMethod     ShowRow,          DWORD
  VirtualMethod     PaintRows
  VirtualMethod     PaintBox,         PRECT, DWORD
  VirtualMethod     PaintCheck,       PRECT, DWORD, DWORD
  VirtualMethod     PaintImage,       HIMAGELIST, DWORD, PRECT, DWORD
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PanStart,         SDWORD, SDWORD
  VirtualMethod     IsDragged,        SDWORD, SDWORD, DWORD
  VirtualMethod     PanMove,          SDWORD, SDWORD
  VirtualMethod     SearchText,       PSTRING, DWORD
  VirtualMethod     EditLabel,        PRECT, PSTRING
  VirtualMethod     EndEdit,          DWORD
  VirtualMethod     EditDone,         PSTRING
  StaticMethod      EditProc,         DWORD, WPARAM, LPARAM, UINT_PTR, DWORD_PTR
  StaticMethod      SortItems,        POINTER, DWORD, POINTER, POINTER
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnPaint,          WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnChar,         WM_CHAR
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnMouseHWheel,  020Eh
  VirtualEvent      OnVScroll,      WM_VSCROLL
  VirtualEvent      OnHScroll,      WM_HSCROLL

  Embed             BarV,           NeoScrollBar
  Embed             BarH,           NeoScrollBar
  DefineVariable    View,           RECT,       {}      ;Area of the rows, client coordinates
  DefineVariable    dTopRow,        DWORD,      0       ;First visible row
  DefineVariable    sdLeft,         SDWORD,     0       ;First visible pixel of the content
  DefineVariable    dRowHeight,     DWORD,      0       ;Used by the last Layout
  DefineVariable    sdBarWidth,     SDWORD,     0       ;0 = no vertical scrollbar
  DefineVariable    sdBarHeight,    SDWORD,     0       ;0 = no horizontal scrollbar
  DefineVariable    dNoBars,        DWORD,      0       ;NVB_xxx
  DefineVariable    dDirty,         DWORD,      FALSE   ;Layout is needed
  DefineVariable    dWheelRows,     DWORD,      3       ;Rows for each step of the wheel
  DefineVariable    sdWheel,        SDWORD,     0       ;Rest of the wheel movement
  DefineVariable    dClrBack,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    sdDragX,        SDWORD,     0       ;Position at the start of a movement
  DefineVariable    sdDragY,        SDWORD,     0
  DefineVariable    dDragTop,       DWORD,      0       ;dTopRow at the start
  DefineVariable    sdDragLeft,     SDWORD,     0       ;sdLeft at the start
  DefineVariable    dPanning,       DWORD,      FALSE   ;Touch: the finger scrolls
  DefineVariable    hEdit,          HWND,       0       ;Text control of EditLabel
  DefineVariable    dEditing,       DWORD,      FALSE   ;EndEdit is running
  DefineVariable    dSearchTime,    DWORD,      0       ;Last typed character
  DefineVariable    cSearch,        CHR,        NEO_VIEW_SEARCH_LEN dup(0)
  DefineVariable    ShapeV,         RECT,       {}      ;Shape of the vertical scrollbar, see ShapeBar
  DefineVariable    ShapeH,         RECT,       {}      ;Shape of the horizontal scrollbar
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_ROW_MOUSE         equ   26                          ;Smallest height of a row
NEO_ROW_TOUCH         equ   44
NEO_VIEW_PAN          equ   8                           ;Way until a finger scrolls
NEO_VIEW_SEARCH       equ   1000                        ;[ms] Pause that starts a new search

;Corners of a scrollbar that lie in the rounded corners of the frame, see ShapeBar
NVC_TOPRIGHT          equ   BIT00
NVC_BOTTOMRIGHT       equ   BIT01
NVC_BOTTOMLEFT        equ   BIT02

CStr szNeoViewEdit,   "OAC_NeoEdit"

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.Changed
; Purpose:    Content or font have changed: arrange everything before the next painting.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollView.Changed, uses xsi
  SetObject xsi
  .if [xsi].hWnd != 0
    .if [xsi].dDirty == FALSE
      mov [xsi].dDirty, TRUE
      invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
    .endif
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollView.Done, uses xsi
  SetObject xsi
  OCall [xsi].BarV::NeoScrollBar.Done
  OCall [xsi].BarH::NeoScrollBar.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.EditDone
; Purpose:    The text control is closed. A descendant redefines it.
; Arguments:  Arg1: -> New text or NULL.
; Return:     Nothing.

Method NeoScrollView.EditDone,, pText:PSTRING
  
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.EditLabel
; Purpose:    Show a text control to change the text of an item.
; Arguments:  Arg1: -> RECT, client coordinates.
;             Arg2: -> Text.
; Return:     xax = Window HANDLE or 0.

Method NeoScrollView.EditLabel, uses xbx xdi xsi, pRect:PRECT, pText:PSTRING
  local Rct:RECT

  SetObject xsi
  OCall xsi.EndEdit, FALSE
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov eax, Rct.left
  sub Rct.right, eax
  mov eax, Rct.top
  sub Rct.bottom, eax
  invoke CreateWindowEx, 0, offset szNeoViewEdit, pText, \
                         WS_CHILD or WS_VISIBLE or ES_AUTOHSCROLL, \
                         Rct.left, Rct.top, Rct.right, Rct.bottom, [xsi].hWnd, 1, hInstance, NULL
  mov xdi, xax
  .if xdi != 0                                          ;0 = the program has no NeoEdit
    mov [xsi].hEdit, xdi
    OCall xsi.OnGetFont, 0, 0
    invoke SendMessage, xdi, WM_SETFONT, xax, FALSE
    invoke SendMessage, xdi, EM_SETSEL, 0, -1
    invoke SetWindowSubclass, xdi, $MethodAddr(NeoScrollView.EditProc), 1, xsi
    invoke SetFocus, xdi
  .endif
  mov xax, xdi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.EditProc
; Purpose:    Window procedure of the text control. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
;             Arg4: ID.
;             Arg5: -> NeoScrollView.
; Return:     xax = Result of the message.

Method NeoScrollView.EditProc, uses xbx, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM, \
                              xID:UINT_PTR, xRefData:DWORD_PTR
  mov xbx, xRefData
  mov eax, uMsg
  .if eax == WM_NCDESTROY
    invoke RemoveWindowSubclass, pSelf, $MethodAddr(NeoScrollView.EditProc), xID
  .elseif eax == WM_GETDLGCODE
    mov eax, DLGC_WANTALLKEYS                           ;Enter and Esc too
    ExitMethod
  .elseif eax == WM_KEYDOWN && (wParam == VK_RETURN || wParam == VK_ESCAPE)
    xor edx, edx
    .if wParam == VK_RETURN
      inc edx
    .endif
    OCall xbx::NeoScrollView.EndEdit, edx
    xor eax, eax
    ExitMethod
  .elseif eax == WM_CHAR && (wParam == VK_RETURN || wParam == VK_ESCAPE || wParam == VK_TAB)
    xor eax, eax
    ExitMethod
  .elseif eax == WM_KILLFOCUS
    invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
    OCall xbx::NeoScrollView.EndEdit, TRUE
    xor eax, eax
    ExitMethod
  .endif
  invoke DefSubclassProc, pSelf, uMsg, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.EndEdit
; Purpose:    Close the text control of EditLabel.
; Arguments:  Arg1: TRUE = take the text, FALSE = discard it.
; Return:     Nothing.

Method NeoScrollView.EndEdit, uses xdi xsi, dAccept:DWORD
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xdi, [xsi].hEdit
  .if xdi != 0 && [xsi].dEditing == FALSE
    mov [xsi].dEditing, TRUE                            ;The loss of the focus comes here too
    .if dAccept != FALSE
      invoke GetWindowText, xdi, addr cText, NEO_TEXT_MAX
      OCall xsi.EditDone, addr cText
    .else
      OCall xsi.EditDone, NULL
    .endif
    invoke GetFocus
    .if xax == xdi
      invoke SetFocus, [xsi].hWnd
    .endif
    m2z [xsi].hEdit
    invoke DestroyWindow, xdi
    mov [xsi].dEditing, FALSE
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetExtent
; Purpose:    Return the width of the content. A descendant redefines it.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoScrollView.GetExtent
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetFootHeight
; Purpose:    Return the height of the area below the rows and the scrollbars. A descendant can redefine it.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoScrollView.GetFootHeight
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetHeadHeight
; Purpose:    Return the height of the area above the rows. A descendant can redefine it.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoScrollView.GetHeadHeight
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetModifiers
; Purpose:    Return the state of Shift and Ctrl.
; Arguments:  None.
; Return:     eax = NVK_xxx.

Method NeoScrollView.GetModifiers, uses xbx
  xor ebx, ebx
  invoke GetKeyState, VK_SHIFT
  .if eax & 8000h
    or ebx, NVK_SHIFT
  .endif
  invoke GetKeyState, VK_CONTROL
  .if eax & 8000h
    or ebx, NVK_CONTROL
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetPageRows
; Purpose:    Return the number of rows that are completely visible, at least 1.
; Arguments:  None.
; Return:     eax = Number of rows.

Method NeoScrollView.GetPageRows
  SetObject xcx
  mov eax, [xcx].View.bottom
  sub eax, [xcx].View.top
  mov ecx, [xcx].dRowHeight
  .if SDWORD ptr eax < ecx || ecx == 0
    mov eax, 1
  .else
    xor edx, edx
    div ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetRowCount
; Purpose:    Return the number of rows. A descendant redefines it.
; Arguments:  None.
; Return:     eax = Number of rows.

Method NeoScrollView.GetRowCount
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetRowHeight
; Purpose:    Return the height of a row for the font, the DPI and the touch mode.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoScrollView.GetRowHeight, uses xbx xdi xsi
  SetObject xsi
  mov edi, $32($OCall(xsi.GetTextHeight))
  mov ebx, NEO_ROW_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NEO_ROW_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  OCall xsi.Scale, 4
  add eax, edi
  uMax eax, ebx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetRowRect
; Purpose:    Return the visible area of a row.
; Arguments:  Arg1: Index of the row.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the row is visible.

Method NeoScrollView.GetRowRect, uses xbx xsi, dRow:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  CloneRect RECT ptr [xbx], [xsi].View, xax
  mov eax, dRow
  .if eax >= [xsi].dTopRow
    sub eax, [xsi].dTopRow
    mul [xsi].dRowHeight
    .if edx == 0 && SDWORD ptr eax >= 0
      add eax, [xbx].RECT.top
      .if SDWORD ptr eax < [xbx].RECT.bottom
        mov [xbx].RECT.top, eax
        add eax, [xsi].dRowHeight
        .if SDWORD ptr eax < [xbx].RECT.bottom
          mov [xbx].RECT.bottom, eax
        .endif
        mov eax, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  invoke MemZero, xbx, sizeof(RECT)
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetTextHeight
; Purpose:    Return the height of a line of text.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoScrollView.GetTextHeight, uses xsi
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov eax, TM.tmHeight
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.GetTextWidth
; Purpose:    Return the width of a text.
; Arguments:  Arg1: -> Text.
; Return:     eax = Width in pixels.

Method NeoScrollView.GetTextWidth, uses xbx xsi, pText:PSTRING
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT

  SetObject xsi
  m2z TextSize.x
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  mov ebx, $32($invoke(StrLength, pText))
  invoke GetTextExtentPoint32, hDC, pText, ebx, addr TextSize
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov eax, TextSize.x
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.IsDragged
; Purpose:    Find out if the pointer has moved since PanStart.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
;             Arg3: Smallest way at 96 DPI.
; Return:     eax = TRUE if it has moved.

Method NeoScrollView.IsDragged, uses xbx xsi, sdX:SDWORD, sdY:SDWORD, dWay:DWORD
  SetObject xsi
  mov ebx, $32($OCall(xsi.Scale, dWay))
  mov eax, sdX
  sub eax, [xsi].sdDragX
  cdq
  xor eax, edx
  sub eax, edx                                          ;|way x|
  mov ecx, eax
  mov eax, sdY
  sub eax, [xsi].sdDragY
  cdq
  xor eax, edx
  sub eax, edx                                          ;|way y|
  .if eax >= ebx || ecx >= ebx
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.Layout
; Purpose:    Compute the area of the rows and arrange the scrollbars.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollView.Layout, uses xbx xdi xsi
  local BarSize:POINT, sdBarW:SDWORD, sdBarH:SDWORD, dPass:DWORD, sdTop:SDWORD, sdLeft:SDWORD
  local sdLength:SDWORD, ScrInfo:SCROLLINFO, dCorners:DWORD

  SetObject xsi
  .if [xsi].BarH.hWnd != 0
    mov [xsi].dDirty, FALSE
    mov [xsi].dRowHeight, $32($OCall(xsi.GetRowHeight))
    m2z [xsi].sdBarWidth
    m2z [xsi].sdBarHeight
    OCall [xsi].BarV::NeoScrollBar.GetIdealSize, addr BarSize
    m2m sdBarW, BarSize.x, eax
    OCall [xsi].BarH::NeoScrollBar.GetIdealSize, addr BarSize
    m2m sdBarH, BarSize.y, eax

    ;A scrollbar takes space, then the other one can be needed too
    mov dPass, 3
    .repeat
      invoke GetClientRect, [xsi].hWnd, addr [xsi].View
      mov ebx, $32($OCall(xsi.Scale, -(NEO_VIEW_RING + 1)))
      GrowRect [xsi].View, ebx
      m2m sdLeft, [xsi].View.left, eax
      m2m sdTop, [xsi].View.top, eax
      mov eax, [xsi].sdBarWidth
      sub [xsi].View.right, eax
      mov eax, [xsi].sdBarHeight
      sub [xsi].View.bottom, eax
      OCall xsi.GetFootHeight
      sub [xsi].View.bottom, eax
      OCall xsi.GetHeadHeight
      add eax, [xsi].View.top
      sMax [xsi].View.bottom, sdTop, ecx
      mov [xsi].View.bottom, ecx
      sMin eax, ecx, eax
      mov [xsi].View.top, eax
      sMax [xsi].View.right, sdLeft, eax
      mov [xsi].View.right, eax

      xor edi, edi                                      ;TRUE = another pass
      mov ebx, $32($OCall(xsi.GetRowCount))
      OCall xsi.GetPageRows
      .if ebx > eax && [xsi].sdBarWidth == 0 && !([xsi].dNoBars & NVB_NOVERT)
        m2m [xsi].sdBarWidth, sdBarW, eax
        inc edi
      .endif
      OCall xsi.GetExtent
      mov ecx, [xsi].View.right
      sub ecx, [xsi].View.left
      .if SDWORD ptr eax > ecx && [xsi].sdBarHeight == 0 && !([xsi].dNoBars & NVB_NOHORZ)
        m2m [xsi].sdBarHeight, sdBarH, eax
        inc edi
      .endif
      dec dPass
    .until edi == 0 || dPass == 0

    mov ScrInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrInfo.fMask, SIF_RANGE or SIF_PAGE
    m2z ScrInfo.nMin
    .if [xsi].sdBarWidth != 0
      mov eax, [xsi].View.bottom
      sub eax, sdTop
      mov sdLength, eax
      invoke SetWindowPos, [xsi].BarV.hWnd, NULL, [xsi].View.right, sdTop, [xsi].sdBarWidth, \
                           sdLength, SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
      mov dCorners, NVC_TOPRIGHT
      OCall xsi.GetFootHeight
      .if eax == 0 && [xsi].sdBarHeight == 0
        or dCorners, NVC_BOTTOMRIGHT
      .endif
      OCall xsi.ShapeBar, [xsi].BarV.hWnd, addr [xsi].ShapeV, [xsi].sdBarWidth, sdLength, dCorners
      OCall xsi.GetRowCount
      dec eax
      mov ScrInfo.nMax, eax
      mov ScrInfo.nPage, $32($OCall(xsi.GetPageRows))
      invoke SetScrollInfo, [xsi].BarV.hWnd, SB_CTL, addr ScrInfo, TRUE
    .else
      invoke ShowWindow, [xsi].BarV.hWnd, SW_HIDE
    .endif
    .if [xsi].sdBarHeight != 0
      mov eax, [xsi].View.right
      sub eax, [xsi].View.left
      mov sdLength, eax
      invoke SetWindowPos, [xsi].BarH.hWnd, NULL, sdLeft, [xsi].View.bottom, sdLength, \
                           [xsi].sdBarHeight, SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
      m2z dCorners
      OCall xsi.GetFootHeight
      .if eax == 0
        or dCorners, NVC_BOTTOMLEFT
        .if [xsi].sdBarWidth == 0
          or dCorners, NVC_BOTTOMRIGHT
        .endif
      .endif
      OCall xsi.ShapeBar, [xsi].BarH.hWnd, addr [xsi].ShapeH, sdLength, [xsi].sdBarHeight, dCorners
      OCall xsi.GetExtent
      dec eax
      mov ScrInfo.nMax, eax
      m2m ScrInfo.nPage, sdLength, eax
      invoke SetScrollInfo, [xsi].BarH.hWnd, SB_CTL, addr ScrInfo, TRUE
    .else
      invoke ShowWindow, [xsi].BarH.hWnd, SW_HIDE
    .endif
    OCall xsi.SetTopRow, [xsi].dTopRow
    OCall xsi.SetLeft, [xsi].sdLeft
    OCall xsi.Scrolled
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnChar
; Purpose:    Event procedure for WM_CHAR message. Search the typed characters.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cChar[4]:CHR

  SetObject xsi
  .if wParam >= ' '
    movzx eax, wParam.DOUBLEWORD.LoWrd
    mov DWORD ptr cChar, eax                            ;Character and terminating zero
    mov edi, $32($invoke(GetMessageTime))
    mov ecx, edi
    sub ecx, [xsi].dSearchTime
    .if ecx > NEO_VIEW_SEARCH
      mov [xsi].cSearch[0], 0
    .endif
    .if wParam != ' ' || [xsi].cSearch[0] != 0          ;A space alone marks an item
      mov [xsi].dSearchTime, edi
      xor ebx, ebx
      ;The same character again goes to the next item, more characters refine the search
      invoke StrComp, addr [xsi].cSearch, addr cChar
      .if eax == 0
        inc ebx
      .else
        .if [xsi].cSearch[0] == 0
          inc ebx
        .endif
        invoke StrLength, addr [xsi].cSearch
        .if eax < NEO_VIEW_SEARCH_LEN - 1
          invoke StrCat, addr [xsi].cSearch, addr cChar
        .endif
      .endif
      OCall xsi.SearchText, addr [xsi].cSearch, ebx     ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  or eax, WS_CLIPCHILDREN
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  mov [xsi].dBackColor, NTC_WINDOW
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, SBS_VERT
  OCall [xsi].BarV::NeoScrollBar.Init, xsi, [xsi].hWnd, addr Def
  invoke ShowWindow, [xsi].BarV.hWnd, SW_HIDE
  mov Def.dStyle, SBS_HORZ
  OCall [xsi].BarH::NeoScrollBar.Init, xsi, [xsi].hWnd, addr Def
  invoke ShowWindow, [xsi].BarH.hWnd, SW_HIDE
  mov [xsi].dDirty, TRUE
  OCall xsi.Layout
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.Changed
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoScrollView.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS or DLGC_WANTCHARS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnHScroll
; Purpose:    Event procedure for WM_HSCROLL message. It comes from the scrollbar.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnHScroll, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ScrInfo:SCROLLINFO

  SetObject xsi
  OCall xsi.EndEdit, TRUE
  mov ebx, [xsi].sdLeft
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == SB_LINELEFT
    OCall xsi.Scale, 20
    sub ebx, eax
  .elseif eax == SB_LINERIGHT
    OCall xsi.Scale, 20
    add ebx, eax
  .elseif eax == SB_PAGELEFT
    add ebx, [xsi].View.left
    sub ebx, [xsi].View.right
  .elseif eax == SB_PAGERIGHT
    add ebx, [xsi].View.right
    sub ebx, [xsi].View.left
  .elseif eax == SB_THUMBTRACK || eax == SB_THUMBPOSITION
    mov ScrInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrInfo.fMask, SIF_TRACKPOS
    invoke GetScrollInfo, [xsi].BarH.hWnd, SB_CTL, addr ScrInfo
    mov ebx, ScrInfo.nTrackPos
  .elseif eax == SB_LEFT
    xor ebx, ebx
  .elseif eax == SB_RIGHT
    mov ebx, 7FFFFFFFh
  .endif
  OCall xsi.SetLeft, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnMouseHWheel
; Purpose:    Event procedure for WM_MOUSEHWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnMouseHWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  sar eax, 17
  OCall xsi.Scale, eax
  mov ebx, [xsi].sdLeft
  add ebx, eax
  OCall xsi.SetLeft, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message. Shift scrolls horizontally.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if [xsi].sdBarWidth == 0 || (eax & MK_SHIFT)
    sar eax, 17                                         ;60 pixels for each step of the wheel
    OCall xsi.Scale, eax
    mov ebx, [xsi].sdLeft
    sub ebx, eax
    OCall xsi.SetLeft, ebx
  .else
    sar eax, 16
    imul eax, [xsi].dWheelRows
    add eax, [xsi].sdWheel
    cdq
    mov ecx, WHEEL_DELTA
    idiv ecx
    mov [xsi].sdWheel, edx
    mov ebx, [xsi].dTopRow
    sub ebx, eax
    OCall xsi.SetTopRow, ebx
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnPaint
; Purpose:    Event procedure for WM_PAINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnPaint, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  ACall xsi.OnPaint, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.Changed
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL message. It comes from the scrollbar.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoScrollView.OnVScroll, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ScrInfo:SCROLLINFO

  SetObject xsi
  OCall xsi.EndEdit, TRUE
  mov ebx, [xsi].dTopRow
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == SB_LINEUP
    dec ebx
  .elseif eax == SB_LINEDOWN
    inc ebx
  .elseif eax == SB_PAGEUP
    OCall xsi.GetPageRows
    sub ebx, eax
  .elseif eax == SB_PAGEDOWN
    OCall xsi.GetPageRows
    add ebx, eax
  .elseif eax == SB_THUMBTRACK || eax == SB_THUMBPOSITION
    mov ScrInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrInfo.fMask, SIF_TRACKPOS
    invoke GetScrollInfo, [xsi].BarV.hWnd, SB_CTL, addr ScrInfo
    mov ebx, ScrInfo.nTrackPos
  .elseif eax == SB_TOP
    xor ebx, ebx
  .elseif eax == SB_BOTTOM
    mov ebx, 7FFFFFFFh
  .endif
  OCall xsi.SetTopRow, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.Paint
; Purpose:    Paint the frame and the rows.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoScrollView.Paint, uses xbx xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, hPrevFont:HFONT

  SetObject xsi
  OCall xsi.GetRowHeight
  .if eax != [xsi].dRowHeight                           ;Other font, DPI or touch mode
    OCall xsi.Changed
  .endif

  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NEO_VIEW_RING))
  GrowRect Rct, ebx
  mov eax, NTC_BORDER
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov eax, NTC_BORDER_DISABLED
  .endif
  OCall xsi.GetFrameColor, eax
  OCall xsi.FillBox, addr Rct, dRadius, eax
  mov ebx, dPixel
  neg ebx
  GrowRect Rct, ebx
  mov eax, [xsi].dClrBack
  .if eax == NEO_CLR_DEFAULT
    OCall xsi.GetColor, NTC_FACE
  .endif
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.FillBox, addr Rct, ebx, eax

  ;Nothing of the rows is painted outside of the view, not with GDI and not with PixelCanvas
  OCall [xsi].Canvas::PixelCanvas.PushClip, addr [xsi].View
  .if eax != FALSE
    m2z [xsi].Canvas.Clip.Origin.x
    m2z [xsi].Canvas.Clip.Origin.y
    invoke SaveDC, [xsi].Canvas.hDC
    invoke IntersectClipRect, [xsi].Canvas.hDC, [xsi].View.left, [xsi].View.top, \
                              [xsi].View.right, [xsi].View.bottom
    OCall xsi.OnGetFont, 0, 0
    mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
    invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
    OCall xsi.PaintRows
    invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    invoke RestoreDC, [xsi].Canvas.hDC, -1
    invoke GdiFlush
    OCall [xsi].Canvas::PixelCanvas.PopClip
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.PaintBox
; Purpose:    Paint the background of a row or a text.
; Arguments:  Arg1: -> RECT.
;             Arg2: NVR_xxx.
; Return:     eax = Color of the text.

Method NeoScrollView.PaintBox, uses xbx xdi xsi, pRect:PRECT, dRowState:DWORD
  local Rct:RECT, dClrText:DWORD, dClrFrame:DWORD, dRadius:DWORD, sdPixel:SDWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov edi, NTC_FACE
  mov dClrText, NTC_TEXT
  mov dClrFrame, NTC_FOCUS
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
    .if dRowState & NVR_SELECTED
      mov edi, NTC_SELECTION
    .endif
  .elseif dRowState & NVR_SELECTED
    .if ([xsi].dCtlState & NEOS_FOCUSED) || [xsi].hEdit != 0
      mov edi, NTC_ACCENT
      mov dClrText, NTC_ACCENT_TEXT
      mov dClrFrame, NTC_ACCENT_TEXT
      .if dRowState & NVR_HOT
        mov edi, NTC_ACCENT_HOT
      .endif
    .else
      mov edi, NTC_SELECTION
      mov dClrText, NTC_TEXT_PRESSED
    .endif
  .elseif dRowState & NVR_HOT
    mov edi, NTC_FACE_HOT
    mov dClrText, NTC_TEXT_HOT
  .endif
  .if (dRowState & NVR_FOCUS) && ([xsi].dCtlState & NEOS_FOCUSED) && !([xsi].dCtlState & NEOS_HIDEFOCUS)
    invoke GdiFlush
    mov eax, [xsi].dClrBack
    .if eax == NEO_CLR_DEFAULT
      OCall xsi.GetColor, NTC_FACE
    .endif
    OCall xsi.PaintFocusBox, addr Rct, edi, eax
    .if eax != FALSE
      OCall xsi.GetColor, dClrText
      ExitMethod
    .endif
  .endif
  mov sdPixel, $32($OCall(xsi.Scale, -1))
  mov ebx, eax
  GrowRect Rct, ebx
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
  invoke GdiFlush
  .if edi != NTC_FACE
    OCall xsi.GetColor, edi
    OCall xsi.FillBox, addr Rct, dRadius, eax
  .endif
  .if (dRowState & NVR_FOCUS) && ([xsi].dCtlState & NEOS_FOCUSED)
    .ifBitClr [xsi].dCtlState, NEOS_HIDEFOCUS
      .if edi == NTC_ACCENT || edi == NTC_ACCENT_HOT    ;The frame is inside of the box
        mov ebx, sdPixel
        GrowRect Rct, ebx
      .endif
      .if dClrFrame == NTC_FOCUS
        OCall xsi.GetFocusColor
      .else
        OCall xsi.GetColor, dClrFrame
      .endif
      OCall xsi.FillBox, addr Rct, dRadius, eax
      mov ebx, sdPixel
      GrowRect Rct, ebx
      add dRadius, ebx
      OCall xsi.GetColor, edi
      OCall xsi.FillBox, addr Rct, dRadius, eax
    .endif
  .endif
  OCall xsi.GetColor, dClrText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.PaintCheck
; Purpose:    Paint the check box of a row.
; Arguments:  Arg1: -> RECT.
;             Arg2: BST_xxx.
;             Arg3: NVR_xxx.
; Return:     Nothing.

Method NeoScrollView.PaintCheck, uses xbx xdi xsi, pRect:PRECT, dMark:DWORD, dRowState:DWORD
  local Rct:RECT, dClrFace:DWORD, dClrBorder:DWORD, dClrMark:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov dClrFace, NTC_FACE
  mov dClrBorder, NTC_BORDER
  mov dClrMark, NTC_ACCENT_TEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrFace, NTC_FACE_DISABLED
    mov dClrBorder, NTC_BORDER_DISABLED
    mov dClrMark, NTC_TEXT_DISABLED
  .else
    .if dMark != BST_UNCHECKED
      mov dClrFace, NTC_ACCENT
      mov dClrBorder, NTC_ACCENT
    .endif
    .if (dRowState & NVR_SELECTED) && ([xsi].dCtlState & NEOS_FOCUSED)
      mov dClrBorder, NTC_ACCENT_TEXT                   ;The row has the color of the accent
    .endif
  .endif
  invoke GdiFlush
  mov edi, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
  OCall xsi.GetColor, dClrBorder
  OCall xsi.FillBox, addr Rct, edi, eax
  mov ebx, $32($OCall(xsi.Scale, -1))
  GrowRect Rct, ebx
  add edi, ebx
  OCall xsi.GetColor, dClrFace
  OCall xsi.FillBox, addr Rct, edi, eax
  OCall xsi.GetColor, dClrMark
  OCall xsi.DrawCheckMark, pRect, dMark, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.PaintImage
; Purpose:    Paint an image of an image list in the center of a RECT.
; Arguments:  Arg1: Image list HANDLE.
;             Arg2: Index.
;             Arg3: -> RECT.
;             Arg4: ILD_xxx.
; Return:     Nothing.

Method NeoScrollView.PaintImage, uses xbx xsi, hImages:HIMAGELIST, dImage:DWORD, pRect:PRECT, dFlags:DWORD
  local sdWidth:SDWORD, sdHeight:SDWORD, sdX:SDWORD, sdY:SDWORD

  SetObject xsi
  .if hImages != 0
    invoke ImageList_GetIconSize, hImages, addr sdWidth, addr sdHeight
    mov xbx, pRect
    mov eax, [xbx].RECT.left
    add eax, [xbx].RECT.right
    sub eax, sdWidth
    sar eax, 1
    mov sdX, eax
    mov eax, [xbx].RECT.top
    add eax, [xbx].RECT.bottom
    sub eax, sdHeight
    sar eax, 1
    mov sdY, eax
    invoke GdiFlush
    invoke ImageList_Draw, hImages, dImage, [xsi].Canvas.hDC, sdX, sdY, dFlags
    invoke GdiFlush
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.PaintRows
; Purpose:    Paint the rows. A descendant redefines it.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollView.PaintRows
  
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.PanMove
; Purpose:    A finger moves: scroll the content with it.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoScrollView.PanMove, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  .if [xsi].dPanning == FALSE
    OCall xsi.IsDragged, sdX, sdY, NEO_VIEW_PAN
    mov [xsi].dPanning, eax
  .endif
  .if [xsi].dPanning != FALSE && [xsi].dRowHeight != 0
    mov eax, sdY
    sub eax, [xsi].sdDragY
    cdq
    idiv [xsi].dRowHeight
    mov ebx, [xsi].dDragTop
    sub ebx, eax
    OCall xsi.SetTopRow, ebx
    mov ebx, [xsi].sdDragLeft
    add ebx, [xsi].sdDragX
    sub ebx, sdX
    OCall xsi.SetLeft, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.PanStart
; Purpose:    A finger or the mouse was pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoScrollView.PanStart, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2m [xsi].sdDragX, sdX, eax
  m2m [xsi].sdDragY, sdY, eax
  m2m [xsi].dDragTop, [xsi].dTopRow, eax
  m2m [xsi].sdDragLeft, [xsi].sdLeft, eax
  mov [xsi].dPanning, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.Scrolled
; Purpose:    The visible part has changed. A descendant can redefine it.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollView.Scrolled
  
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.SearchText
; Purpose:    Select the next item that starts with a text. A descendant redefines it.
; Arguments:  Arg1: -> Text.
;             Arg2: TRUE = start after the selected item, FALSE = with it.
; Return:     Nothing.

Method NeoScrollView.SearchText,, pText:PSTRING, dNext:DWORD
  
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.SetLeft
; Purpose:    Scroll horizontally. The value is limited.
; Arguments:  Arg1: First visible pixel of the content.
; Return:     Nothing.

Method NeoScrollView.SetLeft, uses xbx xsi, sdPos:SDWORD
  SetObject xsi
  OCall xsi.Update
  mov ebx, $32($OCall(xsi.GetExtent))
  sub ebx, [xsi].View.right
  add ebx, [xsi].View.left
  sMin ebx, sdPos, ebx
  sMax ebx, 0, ebx
  .if ebx != [xsi].sdLeft
    mov [xsi].sdLeft, ebx
    OCall xsi.Invalidate
    OCall xsi.Scrolled
  .endif
  .if [xsi].sdBarHeight != 0
    OCall [xsi].BarH::NeoScrollBar.SetPos, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.SetTopRow
; Purpose:    Scroll to a row. The value is limited.
; Arguments:  Arg1: Index of the first visible row.
; Return:     Nothing.

Method NeoScrollView.SetTopRow, uses xbx xsi, sdRow:SDWORD
  SetObject xsi
  OCall xsi.Update
  mov ebx, $32($OCall(xsi.GetRowCount))
  OCall xsi.GetPageRows
  sub ebx, eax
  sMin ebx, sdRow, ebx
  sMax ebx, 0, ebx
  .if ebx != [xsi].dTopRow
    mov [xsi].dTopRow, ebx
    OCall xsi.Invalidate
    OCall xsi.Scrolled
  .endif
  .if [xsi].sdBarWidth != 0
    OCall [xsi].BarV::NeoScrollBar.SetPos, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.ShapeBar
; Purpose:    Cut the corners of a scrollbar that lie in the rounded corners of the frame. The frame
;             is painted there, so all of its corners look alike.
; Arguments:  Arg1: Scrollbar HWND.
;             Arg2: -> RECT, last shape: width, height, corners and radius.
;             Arg3: Width.
;             Arg4: Height.
;             Arg5: NVC_xxx.
; Return:     Nothing.

Method NeoScrollView.ShapeBar, uses xbx xdi xsi, hBar:HWND, pShape:PRECT, dWidth:DWORD, dHeight:DWORD, dCorners:DWORD
  local dRadius:DWORD, dRow:DWORD, sdX:SDWORD, sdY:SDWORD, dCorner:DWORD, hRegion:HRGN
  local sdRight:SDWORD, sdBottom:SDWORD

  SetObject xsi
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  OCall xsi.Scale, 1
  sub dRadius, eax                                      ;Inner radius of the frame

  mov xbx, pShape
  mov eax, dWidth
  mov ecx, dHeight
  mov edx, dCorners
  mov edi, dRadius
  .if eax != [xbx].RECT.left || ecx != [xbx].RECT.top || edx != [xbx].RECT.right || edi != [xbx].RECT.bottom
    mov [xbx].RECT.left, eax
    mov [xbx].RECT.top, ecx
    mov [xbx].RECT.right, edx
    mov [xbx].RECT.bottom, edi
    mov hRegion, $invoke(CreateRectRgn, 0, 0, dWidth, dHeight)
    m2z dRow
    .while TRUE
      mov eax, dRow
      .break .if SDWORD ptr eax >= dRadius

      ;edi = pixels of this row that are not completely inside of the circle
      mov ecx, dRadius
      sub ecx, eax
      imul ecx, ecx
      mov eax, dRadius
      imul eax, eax
      sub eax, ecx                                      ;eax = Radius^2 - (Radius - Row)^2
      xor edi, edi
      .while TRUE
        mov edx, dRadius
        sub edx, edi
        imul edx, edx
        .break .if SDWORD ptr edx <= eax
        inc edi
      .endw

      mov dCorner, NVC_TOPRIGHT
      .while dCorner <= NVC_BOTTOMLEFT
        mov eax, dCorner
        .if eax & dCorners
          m2z sdX
          .if eax != NVC_BOTTOMLEFT
            mov ecx, dWidth
            sub ecx, edi
            mov sdX, ecx
          .endif
          m2m sdY, dRow, ecx
          .if eax != NVC_TOPRIGHT
            mov ecx, dHeight
            sub ecx, dRow
            dec ecx
            mov sdY, ecx
          .endif
          mov eax, sdX
          add eax, edi
          mov sdRight, eax
          mov eax, sdY
          inc eax
          mov sdBottom, eax
          mov xbx, $invoke(CreateRectRgn, sdX, sdY, sdRight, sdBottom)
          invoke CombineRgn, hRegion, hRegion, xbx, RGN_DIFF
          invoke DeleteObject, xbx
        .endif
        shl dCorner, 1
      .endw
      inc dRow
    .endw
    invoke SetWindowRgn, hBar, hRegion, TRUE            ;Windows owns the region now
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.ShowRow
; Purpose:    Scroll until a row is completely visible.
; Arguments:  Arg1: Index of the row.
; Return:     Nothing.

Method NeoScrollView.ShowRow, uses xbx xsi, dRow:DWORD
  SetObject xsi
  OCall xsi.Update
  mov ebx, dRow
  .if ebx < [xsi].dTopRow
    OCall xsi.SetTopRow, ebx
  .else
    OCall xsi.GetPageRows
    mov ecx, [xsi].dTopRow
    add ecx, eax
    .if ebx >= ecx
      sub ebx, eax
      inc ebx
      OCall xsi.SetTopRow, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.SortItems
; Purpose:    Sort an array of pointers. Equal items keep their order.
; Arguments:  Arg1: -> Array.
;             Arg2: Number of items.
;             Arg3: -> PNeoCompareProc.
;             Arg4: Parameter for the comparison.
; Return:     eax = TRUE if succeeded.

Method NeoScrollView.SortItems, uses xbx xdi xsi, pItems:POINTER, dCount:DWORD, pCompare:POINTER, pParam:POINTER
  local pTemp:POINTER, pSource:POINTER, pDest:POINTER
  local dWidth:DWORD, dMid:DWORD, dRight:DWORD

  ;Merge sort: sorted parts of 1, 2, 4... items are merged from one array to the other one
  mov eax, dCount
  .if eax > 1
    shl eax, $Log2(sizeof(POINTER))
    MemAlloc eax
    .if xax == NULL
      ExitMethod
    .endif
    mov pTemp, xax
    mov pDest, xax
    m2m pSource, pItems, xax
    mov dWidth, 1
    .while TRUE
      mov eax, dWidth
      .break .if eax >= dCount
      xor esi, esi                                      ;Position in the destination
      .while esi < dCount
        mov ebx, esi                                    ;Position in the first part
        mov eax, esi
        add eax, dWidth
        uMin eax, dCount, eax
        mov dMid, eax
        mov edi, eax                                    ;Position in the second part
        add eax, dWidth
        uMin eax, dCount, eax
        mov dRight, eax
        .while esi < dRight
          xor eax, eax                                  ;> 0 = take the item of the second part
          .if ebx >= dMid
            inc eax
          .elseif edi < dRight
            mov xcx, pSource
            mov xax, [xcx + sizeof(POINTER)*xbx]
            mov xdx, [xcx + sizeof(POINTER)*xdi]
            invoke PNeoCompareProc ptr pCompare, xax, xdx, pParam
          .endif
          mov xcx, pSource
          .if SDWORD ptr eax > 0
            mov xax, [xcx + sizeof(POINTER)*xdi]
            inc edi
          .else
            mov xax, [xcx + sizeof(POINTER)*xbx]
            inc ebx
          .endif
          mov xdx, pDest
          mov [xdx + sizeof(POINTER)*xsi], xax
          inc esi
        .endw
      .endw
      mov xax, pSource
      mov xcx, pDest
      mov pSource, xcx
      mov pDest, xax
      shl dWidth, 1
    .endw
    mov xax, pSource
    .if xax != pItems
      mov ebx, dCount
      shl ebx, $Log2(sizeof(POINTER))
      invoke MemClone, pItems, pTemp, ebx
    .endif
    MemFree pTemp
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoScrollView.Update
; Purpose:    Arrange everything now if something has changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoScrollView.Update
  SetObject xcx
  .if [xcx].dDirty != FALSE
    OCall xcx.OnNeoLayout, 0, 0
  .endif
MethodEnd

endif
