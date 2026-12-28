; ==================================================================================================
; Title:      NeoDocTab.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoDocTab objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoDocTabClass, "OAC_NeoDocTab"
else
  externdef szNeoDocTabClass:CHR                        ;Defined in the object library
endif

DEF_NEODOCTAB         textequ <DEF_NEOCONTROL>

;Styles
NDTS_NOCLOSE          equ   BIT00                       ;No close buttons
NDTS_ADD              equ   BIT01                       ;Show a + button behind the tabs
NDTS_FIXED            equ   BIT02                       ;The tabs can't be moved

;State of a tab
NDTI_MODIFIED         equ   BIT00                       ;A dot before the text: not saved
NDTI_NOCLOSE          equ   BIT01                       ;This tab has no close button

;Messages
NDTM_SETSTATE         equ   WM_USER + 1                 ;wParam = index, lParam = NDTI_xxx
NDTM_GETSTATE         equ   WM_USER + 2                 ;wParam = index
NDTM_MOVETAB          equ   WM_USER + 3                 ;wParam = index, lParam = new index
NDTM_CLOSETAB         equ   WM_USER + 4                 ;wParam = index, like a click on the button

;Notifications, lParam -> NEO_DTAB_NOTIFY
NDTN_FIRST            equ   -2750
NDTN_CLOSE            equ   NDTN_FIRST - 0              ;The user closes a tab. TRUE = keep it
NDTN_ADD              equ   NDTN_FIRST - 1              ;Click on +
NDTN_MOVED            equ   NDTN_FIRST - 2              ;The user has moved a tab from dOldIndex to dIndex
NDTN_DRAG             equ   NDTN_FIRST - 3              ;A tab is dragged outside the row, see dAction

;Values of dAction for NDTN_DRAG
NDTD_MOVE             equ   0                           ;Pnt has changed
NDTD_DROP             equ   1                           ;The mouse button was released there
NDTD_LEAVE            equ   2                           ;Back in the row, or canceled with Esc

NEO_DTAB_NOTIFY struct
  hdr         NMHDR     <>
  dIndex      DWORD     ?
  dOldIndex   DWORD     ?
  dAction     DWORD     ?
  Pnt         POINT     <>                              ;Mouse in screen coordinates
NEO_DTAB_NOTIFY ends
PNEO_DTAB_NOTIFY typedef ptr NEO_DTAB_NOTIFY


; --------------------------------------------------------------------------------------------------
; Object:     NeoDocTab
; Purpose:    Implement tabs for documents: with close buttons, a + button and moving by dragging.
; Notes:      - It understands the messages of NeoTab and also TCM_GETITEM, TCM_SETITEM and
;             TCM_HITTEST. Like
;               NeoTab it is only the row, the program shows the documents below it.
;             - Close: button of the tab, middle mouse button or Del. The parent gets NDTN_CLOSE
;             and returns TRUE
;               to keep the tab. After that the next tab is selected and the parent gets
;             TCN_SELCHANGE.
;             - NDTS_ADD: + button, also with Ins. The parent gets NDTN_ADD and inserts the tab.
;             - Dragging moves a tab, also Ctrl+Left and Ctrl+Right. The parent gets NDTN_MOVED at
;             the end. Esc
;               brings the tab back. Outside of the row, the parent gets NDTN_DRAG and can move the
;             tab to another
;               place.
;             - If the tabs don't fit, they get narrower. If they still don't fit, they are
;             scrolled with the wheel
;               and a button shows a list of all tabs.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoDocTab", 2 | WS_TABSTOP, x, y, w, h

Object NeoDocTab, NeoDocTabID, NeoTab
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    GetItemRect,    DWORD, PRECT
  RedefineMethod    GetRowHeight
  RedefineMethod    Layout
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnTabHitTest,   WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    ShowItem,       DWORD
  RedefineMethod    Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     CloseTab,       DWORD
  VirtualMethod     GetItemState,   DWORD
  VirtualMethod     MoveTab,        DWORD, DWORD
  VirtualMethod     SetItemState,   DWORD, DWORD
  VirtualMethod     ShowList

  VirtualEvent      OnMButtonDown,  WM_MBUTTONDOWN
  VirtualEvent      OnMButtonUp,    WM_MBUTTONUP
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnTabClose,     NDTM_CLOSETAB
  VirtualEvent      OnTabGetState,  NDTM_GETSTATE
  VirtualEvent      OnTabMove,      NDTM_MOVETAB
  VirtualEvent      OnTabSetState,  NDTM_SETSTATE

  Private
  StaticMethod      CancelDrag
  StaticMethod      EndDrag
  StaticMethod      GetToolRect,  DWORD, PRECT
  StaticMethod      GetCloseRect,   DWORD, PRECT
  StaticMethod      PaintTab,       DWORD
  StaticMethod      SendTabNotify,  DWORD, DWORD, DWORD, DWORD
  PrivateEnd

  DefineVariable    sdRoom,         SDWORD,     0       ;Width for the tabs
  DefineVariable    sdTotal,        SDWORD,     0       ;Width of all tabs
  DefineVariable    sdScroll,       SDWORD,     0
  DefineVariable    dListButton,    DWORD,      FALSE   ;Not all tabs are visible
  DefineVariable    dDragging,      DWORD,      FALSE
  DefineVariable    dOutside,       DWORD,      FALSE   ;The dragged tab is outside of the row
  DefineVariable    dStartIndex,    DWORD,      0       ;Of the dragged tab
  DefineVariable    PressPnt,       POINT,      {}
  DefineVariable    sdGrab,         SDWORD,     0       ;Mouse - left side of the tab
  DefineVariable    sdDragPos,      SDWORD,     0       ;Left side of the dragged tab
  DefineVariable    dMiddlePart,    DWORD,      0       ;WM_MBUTTONDOWN

  RedefineVariable  pClassName,     offset szNeoDocTabClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NDT_HEIGHT            equ   34                          ;Metrics at 96 DPI
NDT_HEIGHT_TOUCH      equ   46
NDT_PADDING           equ   12                          ;Space beside the text
NDT_GAP               equ   6                           ;Between text and button, button and border
NDT_BUTTON            equ   20                          ;Close button
NDT_BUTTON_TOUCH      equ   32
NDT_DOT               equ   14                          ;Width of the dot with its space
NDT_MAXIMUM           equ   240                         ;Width of a tab
NDT_SMALL             equ   110                         ;They don't get narrower
NDT_WHEEL             equ   60                          ;Pixels for a step of the wheel
NDT_LINE              equ   3                           ;Line above the selected tab

;Parts: 1 to n = tab
NDT_CLOSE             equ   10000h                      ;+ tab
NDT_ADD               equ   20000h
NDT_LIST              equ   20001h


.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.CancelDrag
; Purpose:    Bring the dragged tab back.
; Arguments:  None.
; Return:     Nothing.

Method NeoDocTab.CancelDrag, uses xbx xsi
  SetObject xsi
  .if [xsi].dDragging != FALSE
    mov ebx, [xsi].dCurSel
    m2z [xsi].dDragging
    OCall xsi.MoveTab, ebx, [xsi].dStartIndex
    OCall xsi.Invalidate
    .if [xsi].dOutside != FALSE
      m2z [xsi].dOutside
      OCall xsi.SendTabNotify, NDTN_DRAG, [xsi].dStartIndex, [xsi].dStartIndex, NDTD_LEAVE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.CloseTab
; Purpose:    Close a tab as the user does it. The parent can refuse it.
; Arguments:  Arg1: Index.
; Return:     eax = TRUE if the tab is closed. The object can be destroyed.

Method NeoDocTab.CloseTab, uses xbx xdi xsi, dIndex:DWORD
  local hControl:HWND, dCount:DWORD, dSelected:DWORD

  SetObject xsi
  OCall xsi.GetItem, dIndex
  .if xax == NULL
    ExitMethod
  .endif
  m2m hControl, [xsi].hWnd, xax
  m2m dCount, [xsi].Items.dCount, eax
  OCall xsi.SendTabNotify, NDTN_CLOSE, dIndex, dIndex, 0
  mov ebx, eax
  invoke IsWindow, hControl
  .if eax == FALSE || ebx != FALSE
    xor eax, eax
    ExitMethod
  .endif
  mov eax, dCount
  .if eax == [xsi].Items.dCount                         ;The parent has not deleted it itself
    mov eax, [xsi].dCurSel
    xor ecx, ecx
    .if eax == dIndex
      inc ecx
    .endif
    mov dSelected, ecx
    OCall xsi.DeleteItem, dIndex
    .if dSelected != FALSE && [xsi].Items.dCount != 0
      ;The next one, or the last
      mov ebx, [xsi].Items.dCount
      dec ebx
      uMin ebx, dIndex, ebx
      OCall xsi.SetCurSel, ebx
      OCall xsi.NotifyParent                            ;Last call, it can destroy the object
    .endif
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoDocTab.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov eax, [xsi].Items.dCount
  inc eax
  .if dAction == NAX_INVOKE && eax == sdValue && ([xsi].dStyle & NDTS_ADD)
    OCall xsi.SendTabNotify, NDTN_ADD, 0, 0, 0          ;Last call, it can destroy the object
    mov eax, NAR_OK
  .else
    ACall xsi.DoAccess, dAction, sdValue
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.EndDrag
; Purpose:    The mouse button was released, the tab stays where it is.
; Arguments:  None.
; Return:     Nothing. The object can be destroyed.

Method NeoDocTab.EndDrag, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].dCurSel
  m2z [xsi].dDragging
  OCall xsi.Invalidate
  .if [xsi].dOutside != FALSE
    m2z [xsi].dOutside
    OCall xsi.SendTabNotify, NDTN_DRAG, ebx, ebx, NDTD_DROP
  .elseif ebx != [xsi].dStartIndex
    OCall xsi.SendTabNotify, NDTN_MOVED, ebx, [xsi].dStartIndex, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetAccess
; Purpose:    Describe the control for screen readers. The + button is the last part.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoDocTab.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  mov edi, [xbx].dPart
  .if edi != 0 && edi > [xsi].Items.dCount
    m2z [xbx].dPart
    ACall xsi.GetAccess, xbx
    mov [xbx].dPart, edi
    mov [xbx].dType, UIA_ButtonControlTypeId
    mov [xbx].dPatterns, NAP_INVOKE
    BitClr [xbx].dFlags, NAF_FOCUSED
    BitSet [xbx].dFlags, NAF_NAME
    OCall xsi.CopyAccessText, [xbx].pName, $OfsCStr("New tab")
    OCall xsi.GetToolRect, NDT_ADD, addr [xbx].Bounds
  .else
    ACall xsi.GetAccess, xbx
    .if edi != 0 && [xbx].pName != NULL
      dec edi
      OCall xsi.GetItemState, edi
      .if eax & NDTI_MODIFIED
        invoke StrLengthW, [xbx].pName
        .if eax < 250
          mov xdx, [xbx].pName
          lea xdx, [xdx + sizeof(CHRW)*xax]
          mov DWORD ptr [xdx], 002A0020h                ;" *"
          mov CHRW ptr [xdx + 2*sizeof(CHRW)], 0
        .endif
      .endif
    .endif
  .endif
  .ifBitSet [xsi].dStyle, NDTS_ADD
    mov eax, [xsi].Items.dCount
    inc eax
    mov [xbx].dParts, eax
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetToolRect
; Purpose:    Return the area of the + button or of the list button.
; Arguments:  Arg1: NDT_ADD or NDT_LIST.
;             Arg2: -> RECT.
; Return:     eax = TRUE if the button is visible.

Method NeoDocTab.GetToolRect, uses xbx xdi xsi, dPart:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke MemZero, xbx, sizeof(RECT)
  mov edi, [xsi].dRowHeight
  mov eax, [xsi].sdTotal
  sMin eax, [xsi].sdRoom, eax
  .if dPart == NDT_ADD
    .ifBitClr [xsi].dStyle, NDTS_ADD
      xor eax, eax
      ExitMethod
    .endif
  .else
    .if [xsi].dListButton == FALSE
      xor eax, eax
      ExitMethod
    .endif
    .ifBitSet [xsi].dStyle, NDTS_ADD
      add eax, edi
    .endif
  .endif
  mov [xbx].RECT.left, eax
  add eax, edi
  mov [xbx].RECT.right, eax
  mov [xbx].RECT.bottom, edi
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetCloseRect
; Purpose:    Return the area of the close button of a tab.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT.
; Return:     eax = TRUE if the tab has a button.

Method NeoDocTab.GetCloseRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  OCall xsi.GetItemState, dIndex
  .if (eax & NDTI_NOCLOSE) || ([xsi].dStyle & NDTS_NOCLOSE)
    xor eax, eax
    ExitMethod
  .endif
  mov xbx, pRect
  OCall xsi.GetItemRect, dIndex, xbx
  .if eax == FALSE
    ExitMethod
  .endif
  mov eax, NDT_BUTTON
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NDT_BUTTON_TOUCH
  .endif
  mov edi, $32($OCall(xsi.Scale, eax))
  OCall xsi.Scale, NDT_GAP
  sub [xbx].RECT.right, eax
  mov eax, [xbx].RECT.right
  sub eax, edi
  mov [xbx].RECT.left, eax
  mov eax, [xbx].RECT.top
  add eax, [xbx].RECT.bottom
  sub eax, edi
  sar eax, 1
  mov [xbx].RECT.top, eax
  add eax, edi
  mov [xbx].RECT.bottom, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetIdealSize
; Purpose:    Return the size that shows all texts completely, not more than the maximum width of a
;             tab.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoDocTab.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.Layout
  mov eax, [xsi].dRowHeight
  mov [xbx].POINT.y, eax
  .ifBitClr [xsi].dStyle, NDTS_ADD
    xor eax, eax
  .endif
  add eax, [xsi].sdTotal
  mov [xbx].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetItemRect
; Purpose:    Return the area of a tab.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the tab is visible.

Method NeoDocTab.GetItemRect, uses xbx xsi, dIndex:DWORD, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke MemZero, xbx, sizeof(RECT)
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov ecx, [xax].NEO_ITEM.sdPos
    sub ecx, [xsi].sdScroll
    mov edx, dIndex
    .if [xsi].dDragging != FALSE && [xsi].dOutside == FALSE && edx == [xsi].dCurSel
      mov ecx, [xsi].sdDragPos
    .endif
    mov [xbx].RECT.left, ecx
    add ecx, [xax].NEO_ITEM.sdSize
    mov [xbx].RECT.right, ecx
    m2m [xbx].RECT.bottom, [xsi].dRowHeight, eax
    xor eax, eax
    mov edx, [xbx].RECT.left
    .if SDWORD ptr ecx > 0 && SDWORD ptr edx < [xsi].sdRoom
      inc eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetItemState
; Purpose:    Return the state of a tab.
; Arguments:  Arg1: Index.
; Return:     eax = NDTI_xxx.

Method NeoDocTab.GetItemState,, dIndex:DWORD
  SetObject xcx
  OCall xcx.GetItem, dIndex
  .if xax != NULL
    mov eax, [xax].NEO_ITEM.dState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.GetRowHeight
; Purpose:    Return the height of the tabs for the font, the DPI and the touch mode.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoDocTab.GetRowHeight, uses xbx xsi
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, NDT_HEIGHT
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NDT_HEIGHT_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  OCall xsi.Scale, 2*NDT_LINE + 6
  add eax, TM.tmHeight
  uMax eax, ebx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.Layout
; Purpose:    Measure the texts and calculate the width of the tabs.
; Arguments:  None.
; Return:     Nothing.

Method NeoDocTab.Layout, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, sdPos:SDWORD, dIndex:DWORD, dLength:DWORD
  local Rct:RECT, sdBase:SDWORD, sdClose:SDWORD, sdDot:SDWORD, sdLimit:SDWORD, sdSmall:SDWORD
  local sdPadding:SDWORD

  SetObject xsi
  mov [xsi].dRowHeight, $32($OCall(xsi.GetRowHeight))
  mov sdPadding, $32($OCall(xsi.Scale, NDT_PADDING))
  mov eax, NDT_BUTTON
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov eax, NDT_BUTTON_TOUCH
  .endif
  mov sdClose, $32($OCall(xsi.Scale, eax))
  OCall xsi.Scale, 2*NDT_GAP
  add sdClose, eax                                      ;It replaces the padding on the right side
  mov eax, sdPadding
  sub sdClose, eax
  mov sdDot, $32($OCall(xsi.Scale, NDT_DOT))
  mov sdLimit, $32($OCall(xsi.Scale, NDT_MAXIMUM))
  mov sdSmall, $32($OCall(xsi.Scale, NDT_SMALL))
  invoke GetClientRect, [xsi].hWnd, addr Rct

  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  m2z [xsi].sdTotal
  .ColForEach [xsi].Items, dIndex
    mov xbx, xax
    lea xdi, [xbx + sizeof(NEO_ITEM)]
    mov dLength, $32($invoke(StrLength, xdi))
    invoke GetTextExtentPoint32, hDC, xdi, dLength, addr TextSize
    mov eax, sdPadding
    shl eax, 1
    add eax, TextSize.x
    add eax, 2                                          ;Rounding of DrawText
    .if !([xsi].dStyle & NDTS_NOCLOSE) && !([xbx].NEO_ITEM.dState & NDTI_NOCLOSE)
      add eax, sdClose
    .endif
    .if [xbx].NEO_ITEM.dState & NDTI_MODIFIED
      add eax, sdDot
    .endif
    sMin eax, sdLimit, eax
    mov [xbx].NEO_ITEM.sdSize, eax
    add [xsi].sdTotal, eax
  .ColNext
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC

  ;Room for the tabs
  mov eax, Rct.right
  .ifBitSet [xsi].dStyle, NDTS_ADD
    sub eax, [xsi].dRowHeight
  .endif
  mov [xsi].sdRoom, eax
  m2z [xsi].dListButton
  .if SDWORD ptr eax < [xsi].sdTotal
    ;The widest tabs get narrower, until all fit
    .while TRUE
      mov eax, sdLimit
      .break .if SDWORD ptr eax <= sdSmall
      dec sdLimit
      m2z [xsi].sdTotal
      .ColForEach [xsi].Items, dIndex
        mov ecx, [xax].NEO_ITEM.sdSize
        sMin ecx, sdLimit, ecx
        mov [xax].NEO_ITEM.sdSize, ecx
        add [xsi].sdTotal, ecx
      .ColNext
      mov eax, [xsi].sdTotal
      .break .if SDWORD ptr eax <= [xsi].sdRoom
    .endw
    mov eax, [xsi].sdTotal
    .if SDWORD ptr eax > [xsi].sdRoom
      mov [xsi].dListButton, TRUE
      mov eax, [xsi].dRowHeight
      sub [xsi].sdRoom, eax
    .endif
  .endif
  .if SDWORD ptr [xsi].sdRoom < 0
    m2z [xsi].sdRoom
  .endif

  m2z sdPos
  .ColForEach [xsi].Items, dIndex
    m2m [xax].NEO_ITEM.sdPos, sdPos, ecx
    mov ecx, [xax].NEO_ITEM.sdSize
    add sdPos, ecx
  .ColNext
  mov eax, [xsi].sdTotal
  sub eax, [xsi].sdRoom
  sMin eax, [xsi].sdScroll, eax
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov [xsi].sdScroll, eax
  .if [xsi].dCurSel != NEO_NOITEM && [xsi].dDragging == FALSE
    OCall xsi.ShowItem, [xsi].dCurSel
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.MoveTab
; Purpose:    Move a tab. It stays selected if it was.
; Arguments:  Arg1: Index.
;             Arg2: New index.
; Return:     eax = TRUE if succeeded.

Method NeoDocTab.MoveTab, uses xbx xdi xsi, dIndex:DWORD, dNewIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  mov ecx, dNewIndex
  .if eax >= [xsi].Items.dCount || ecx >= [xsi].Items.dCount
    xor eax, eax
    ExitMethod
  .endif
  .if eax != ecx
    mov xdi, $OCall(xsi.GetItem, eax)
    OCall [xsi].Items::DataCollection.DeleteAt, dIndex
    OCall [xsi].Items::DataCollection.InsertAt, dNewIndex, xdi
    ;Selected tab
    mov eax, [xsi].dCurSel
    mov ecx, dIndex
    mov edx, dNewIndex
    .if eax != NEO_NOITEM
      .if eax == ecx
        mov eax, edx
      .elseif eax > ecx && eax <= edx
        dec eax
      .elseif eax < ecx && eax >= edx
        inc eax
      .endif
      mov [xsi].dCurSel, eax
    .endif
    OCall xsi.ItemsChanged
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Keys that the control wants.

Method NeoDocTab.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DLGC_WANTARROWS
  .if [xcx].dDragging != FALSE
    or eax, DLGC_WANTALLKEYS                            ;Esc must not close the dialog
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDocTab.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  .if [xsi].dDragging != FALSE
    .if ebx == VK_ESCAPE
      invoke ReleaseCapture                             ;Calls PartCancel
    .endif
    xor eax, eax
    ExitMethod
  .endif
  .if ebx == VK_DELETE
    .if !([xsi].dStyle & NDTS_NOCLOSE) && [xsi].dCurSel != NEO_NOITEM
      OCall xsi.GetItemState, [xsi].dCurSel
      .if !(eax & NDTI_NOCLOSE)
        OCall xsi.CloseTab, [xsi].dCurSel               ;Last call, it can destroy the object
      .endif
    .endif
  .elseif ebx == VK_INSERT
    .ifBitSet [xsi].dStyle, NDTS_ADD
      OCall xsi.SendTabNotify, NDTN_ADD, 0, 0, 0        ;Last call, it can destroy the object
    .endif
  .else
    .if ebx == VK_LEFT || ebx == VK_RIGHT
      invoke GetKeyState, VK_CONTROL
      .if ax & 8000h
        .if !([xsi].dStyle & NDTS_FIXED) && [xsi].dCurSel != NEO_NOITEM
          mov edi, [xsi].dCurSel
          .if ebx == VK_LEFT
            lea ebx, [edi - 1]
          .else
            lea ebx, [edi + 1]
          .endif
          .if ebx < [xsi].Items.dCount
            OCall xsi.MoveTab, edi, ebx
            OCall xsi.SendTabNotify, NDTN_MOVED, ebx, edi, 0 ;Last call, it can destroy the object
          .endif
        .endif
        xor eax, eax
        ExitMethod
      .endif
    .endif
    ACall xsi.OnKeyDown, wParam, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnMButtonDown
; Purpose:    Event procedure for WM_MBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDocTab.OnMButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  PntS2Pnt Pnt, lParam
  OCall xsi.PartAt, Pnt.x, Pnt.y
  and eax, not NDT_CLOSE
  mov [xsi].dMiddlePart, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnMButtonUp
; Purpose:    Event procedure for WM_MBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDocTab.OnMButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  PntS2Pnt Pnt, lParam
  OCall xsi.PartAt, Pnt.x, Pnt.y
  and eax, not NDT_CLOSE
  mov ebx, eax
  .if eax == [xsi].dMiddlePart && eax != 0 && eax < NDT_CLOSE && [xsi].dDragging == FALSE
    dec ebx
    OCall xsi.GetItemState, ebx
    .if !(eax & NDTI_NOCLOSE) && !([xsi].dStyle & NDTS_NOCLOSE)
      OCall xsi.CloseTab, ebx                           ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoDocTab.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dListButton != FALSE && [xsi].dDragging == FALSE
    mov ebx, $32($OCall(xsi.Scale, NDT_WHEEL))
    mov eax, DWORD ptr wParam
    sar eax, 16
    imul eax, ebx
    cdq
    mov ecx, 120
    idiv ecx
    mov ecx, [xsi].sdScroll
    sub ecx, eax
    mov eax, [xsi].sdTotal
    sub eax, [xsi].sdRoom
    sMin ecx, eax, ecx
    sMax ecx, 0, ecx
    mov [xsi].sdScroll, ecx
    OCall xsi.Invalidate
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnTabClose
; Purpose:    Event procedure for NDTM_CLOSETAB message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tab is closed.

Method NeoDocTab.OnTabClose,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CloseTab, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnTabGetState
; Purpose:    Event procedure for NDTM_GETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = NDTI_xxx.

Method NeoDocTab.OnTabGetState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItemState, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnTabHitTest
; Purpose:    Event procedure for TCM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the tab or -1.

Method NeoDocTab.OnTabHitTest, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xbx, lParam
  OCall xcx.PartAt, [xbx].TCHITTESTINFO.pt.x, [xbx].TCHITTESTINFO.pt.y
  mov [xbx].TCHITTESTINFO.flags, TCHT_ONITEMLABEL
  .ifBitSet eax, NDT_CLOSE
    mov [xbx].TCHITTESTINFO.flags, TCHT_ONITEMICON
    and eax, not NDT_CLOSE
  .endif
  dec eax
  .if eax >= NDT_CLOSE
    mov [xbx].TCHITTESTINFO.flags, TCHT_NOWHERE
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnTabMove
; Purpose:    Event procedure for NDTM_MOVETAB message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDocTab.OnTabMove,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr lParam
  OCall xcx.MoveTab, DWORD ptr wParam, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.OnTabSetState
; Purpose:    Event procedure for NDTM_SETSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoDocTab.OnTabSetState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr lParam
  OCall xcx.SetItemState, DWORD ptr wParam, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.Paint
; Purpose:    Paint the control.
; Arguments:  Arg1: -> RECT.
; Return:     Nothing.

Method NeoDocTab.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hPrevFont:HFONT, dClr:COLORREF, dSaved:DWORD

  SetObject xsi
  OCall xsi.GetRowHeight
  .if eax != [xsi].dRowHeight                           ;Other font, DPI or touch mode
    invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  .endif

  ;Line below all tabs
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, [xsi].dRowHeight
  mov Rct.bottom, ebx
  OCall xsi.Scale, 1
  sub ebx, eax
  mov Rct.top, ebx
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax

  ;Buttons
  mov edi, NDT_ADD
  .while edi <= NDT_LIST
    OCall xsi.GetToolRect, edi, addr Rct
    .if eax != FALSE
      mov ebx, $32($OCall(xsi.Scale, -5))
      GrowRect Rct, ebx
      mov ebx, NTC_WINDOWTEXT
      .ifBitSet [xsi].dCtlState, NEOS_DISABLED
        mov ebx, NTC_TEXT_DISABLED
      .elseif edi == [xsi].dHotPart
        mov ebx, NTC_FACE_HOT
        .if edi == [xsi].dPressedPart
          mov ebx, NTC_FACE_PRESSED
        .endif
        mov dClr, $32($OCall(xsi.GetColor, ebx))
        mov ebx, $32($OCall(xsi.Scale, NEO_RADIUS))
        OCall xsi.FillBox, addr Rct, ebx, dClr
        mov ebx, NTC_TEXT_HOT
      .endif
      mov dClr, $32($OCall(xsi.GetColor, ebx))
      mov ebx, NEO_SYM_ADD
      .if edi == NDT_LIST
        mov ebx, NEO_SYM_LIST
      .endif
      OCall xsi.DrawSymbol, addr Rct, ebx, dClr
    .endif
    inc edi
  .endw

  ;Tabs, the selected one is the last
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  m2m Rct.right, [xsi].sdRoom, eax
  OCall [xsi].Canvas::PixelCanvas.PushClip, addr Rct
  mov dSaved, $32($invoke(SaveDC, [xsi].Canvas.hDC))
  invoke IntersectClipRect, [xsi].Canvas.hDC, 0, 0, Rct.right, Rct.bottom
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    .if ebx != [xsi].dCurSel
      OCall xsi.PaintTab, ebx
    .endif
    inc ebx
  .endw
  .if [xsi].dCurSel != NEO_NOITEM
    OCall xsi.PaintTab, [xsi].dCurSel
  .endif
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke RestoreDC, [xsi].Canvas.hDC, dSaved
  OCall [xsi].Canvas::PixelCanvas.PopClip
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.PaintTab
; Purpose:    Paint a tab.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoDocTab.PaintTab, uses xbx xdi xsi, dIndex:DWORD
  local Tab:RECT, Rct:RECT, Close:RECT, dClose:DWORD, dClrText:DWORD, dClr:COLORREF, sdPixel:SDWORD
  local dState:DWORD, dHot:DWORD

  SetObject xsi
  OCall xsi.GetItemRect, dIndex, addr Tab
  .if eax == FALSE
    ExitMethod
  .endif
  mov dClose, $32($OCall(xsi.GetCloseRect, dIndex, addr Close))
  mov dState, $32($OCall(xsi.GetItemState, dIndex))
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov eax, [xsi].dHotPart
  .if eax < NDT_ADD
    and eax, not NDT_CLOSE
  .endif
  dec eax
  m2z dHot
  .if eax == dIndex && !([xsi].dCtlState & NEOS_DISABLED)
    inc dHot
  .endif

  mov dClrText, NTC_WINDOWTEXT
  mov eax, dIndex
  mov xdx, [xsi].pTheme
  .if [xdx].$Obj(NeoTheme).dState & NTS_EDGES
    ;A raised card, the selected one is open to the page
    CloneRect Rct, Tab, xax
    mov eax, dIndex
    .if eax != [xsi].dCurSel
      mov edi, $32($OCall(xsi.Scale, NDT_LINE))
      add Rct.top, edi
    .endif
    OCall xsi.GetColor, NTC_BUTTON
    OCall xsi.FillBox, addr Rct, 0, eax
    OCall xsi.PaintEdge, addr Rct, NEO_EDGE_RAISED
    mov ebx, NTC_EDGE_LIGHT
    mov edi, sdPixel
    mov eax, Rct.bottom
    sub eax, edi
    mov ecx, dIndex
    .if ecx == [xsi].dCurSel
      mov ebx, NTC_BUTTON
      sub eax, edi
      shl edi, 1
      add Rct.left, edi
      sub Rct.right, edi
    .endif
    mov Rct.top, eax
    OCall xsi.GetColor, ebx
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif

  mov eax, dIndex
  .if eax == [xsi].dCurSel
    ;Border: left, top and right side. The tab covers the line below all tabs
    mov xdx, [xsi].pTheme
    .ifBitClr [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      mov dClr, $32($OCall(xsi.GetColor, NTC_BORDER_DISABLED))
      OCall xsi.FillBox, addr Tab, 0, dClr
      CloneRect Rct, Tab, xax
      mov eax, sdPixel
      add Rct.left, eax
      sub Rct.right, eax
      add Rct.top, eax
      mov dClr, $32($OCall(xsi.GetColor, [xsi].dBackColor))
      OCall xsi.FillBox, addr Rct, 0, dClr
      ;Accent line
      CloneRect Rct, Tab, xax
      mov Rct.bottom, $32($OCall(xsi.Scale, NDT_LINE))
      mov eax, NTC_ACCENT
      .ifBitSet [xsi].dCtlState, NEOS_DISABLED
        mov eax, NTC_BORDER_DISABLED
      .endif
      mov dClr, $32($OCall(xsi.GetColor, eax))
      OCall xsi.FillBox, addr Rct, 0, dClr
    .endif
    ;Focus ring
    CloneRect Rct, Tab, xax
    mov edi, $32($OCall(xsi.Scale, 3))
    add Rct.left, edi
    sub Rct.right, edi
    sub Rct.bottom, edi
    shl edi, 1
    add Rct.top, edi
    .if dClose != FALSE
      m2m Rct.right, Close.left, eax
    .endif
    OCall xsi.PaintFocus, addr Rct
  .elseif dHot != FALSE
    CloneRect Rct, Tab, xax
    mov edi, $32($OCall(xsi.Scale, 4))
    add Rct.top, edi
    sub Rct.bottom, edi
    shr edi, 1
    add Rct.left, edi
    sub Rct.right, edi
    mov dClr, $32($OCall(xsi.GetColor, NTC_FACE_HOT))
    mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
    OCall xsi.FillBox, addr Rct, edi, dClr
    mov dClrText, NTC_TEXT_HOT
  .endif
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
  .endif

  ;Close button
  .if dClose != FALSE
    mov ebx, dClrText
    mov eax, dIndex
    add eax, NDT_CLOSE + 1
    .if eax == [xsi].dHotPart && !([xsi].dCtlState & NEOS_DISABLED)
      mov ebx, NTC_FACE_PRESSED
      mov dClr, $32($OCall(xsi.GetColor, ebx))
      mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
      OCall xsi.FillBox, addr Close, edi, dClr
      mov ebx, NTC_TEXT_PRESSED
    .endif
    mov dClr, $32($OCall(xsi.GetColor, ebx))
    OCall xsi.DrawSymbol, addr Close, NEO_SYM_CLOSE, dClr
  .endif

  ;Text
  mov dClr, $32($OCall(xsi.GetColor, dClrText))
  CloneRect Rct, Tab, xax
  mov edi, $32($OCall(xsi.Scale, NDT_PADDING))
  add Rct.left, edi
  sub Rct.right, edi
  .if dClose != FALSE
    mov edi, $32($OCall(xsi.Scale, NDT_GAP))
    mov eax, Close.left
    sub eax, edi
    mov Rct.right, eax
  .endif
  .if dState & NDTI_MODIFIED
    CloneRect Close, Rct, xax
    mov edi, $32($OCall(xsi.Scale, 8))
    mov eax, Close.left
    add eax, edi
    mov Close.right, eax
    OCall xsi.DrawSymbol, addr Close, NEO_SYM_DOT, dClr
    mov edi, $32($OCall(xsi.Scale, NDT_DOT))
    add Rct.left, edi
  .endif
  invoke SetTextColor, [xsi].Canvas.hDC, dClr
  OCall xsi.GetItem, dIndex
  lea xdi, [xax + sizeof(NEO_ITEM)]
  invoke DrawText, [xsi].Canvas.hDC, xdi, -1, addr Rct, \
                   DT_SINGLELINE or DT_LEFT or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Part or NEO_PART_NONE.

Method NeoDocTab.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  mov eax, sdY
  .if SDWORD ptr eax < 0 || SDWORD ptr eax >= [xsi].dRowHeight
    xor eax, eax
    ExitMethod
  .endif
  mov eax, sdX
  .if SDWORD ptr eax >= [xsi].sdRoom || SDWORD ptr eax >= [xsi].sdTotal
    mov ebx, NDT_ADD
    .while ebx <= NDT_LIST
      OCall xsi.GetToolRect, ebx, addr Rct
      mov ecx, sdX
      .if eax != FALSE && SDWORD ptr ecx >= Rct.left && SDWORD ptr ecx < Rct.right
        mov eax, ebx
        ExitMethod
      .endif
      inc ebx
    .endw
    xor eax, eax
    ExitMethod
  .endif
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItemRect, ebx, addr Rct
    mov ecx, sdX
    .if eax != FALSE && SDWORD ptr ecx >= Rct.left && SDWORD ptr ecx < Rct.right
      OCall xsi.GetCloseRect, ebx, addr Rct
      inc ebx
      mov ecx, sdX
      mov edx, sdY
      .if eax != FALSE && SDWORD ptr ecx >= Rct.left && SDWORD ptr ecx < Rct.right && \
          SDWORD ptr edx >= Rct.top && SDWORD ptr edx < Rct.bottom
        or ebx, NDT_CLOSE
      .endif
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.PartCancel
; Purpose:    The capture was lost, or Esc was pressed.
; Arguments:  None.
; Return:     Nothing.

Method NeoDocTab.PartCancel
  SetObject xcx
  OCall xcx.CancelDrag
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.PartDrag
; Purpose:    The mouse was moved while a part is pressed.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing. The object can be destroyed.

Method NeoDocTab.PartDrag, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local sdWidth:SDWORD, dLimit:DWORD, dIndex:DWORD, CRect:RECT

  SetObject xsi
  mov ebx, [xsi].dPressedPart
  .if ebx >= NDT_CLOSE || [xsi].dCurSel == NEO_NOITEM || ([xsi].dStyle & NDTS_FIXED)
    ExitMethod
  .endif
  .if [xsi].dDragging == FALSE
    dec ebx
    .if ebx != [xsi].dCurSel                            ;The parent has refused it
      ExitMethod
    .endif
    mov dLimit, $32($invoke(GetSystemMetrics, SM_CXDRAG))
    mov eax, sdX
    sub eax, [xsi].PressPnt.x
    .if SDWORD ptr eax < 0
      neg eax
    .endif
    mov ecx, sdY
    sub ecx, [xsi].PressPnt.y
    .if SDWORD ptr ecx < 0
      neg ecx
    .endif
    .if eax <= dLimit && ecx <= dLimit
      ExitMethod
    .endif
    m2m [xsi].dStartIndex, [xsi].dCurSel, eax
    m2z [xsi].dOutside
    mov [xsi].dDragging, TRUE
    invoke GetFocus
    .if xax != [xsi].hWnd                               ;For Esc
      invoke SetFocus, [xsi].hWnd
    .endif
  .endif

  ;Outside: more than the height of the row away from it, in any direction
  xor ebx, ebx
  mov eax, sdY
  mov ecx, [xsi].dRowHeight
  .if SDWORD ptr eax >= 0
    sub eax, ecx
  .else
    neg eax
  .endif
  .if SDWORD ptr eax > ecx
    inc ebx
  .else
    invoke GetClientRect, [xsi].hWnd, addr CRect
    mov eax, sdX
    mov ecx, [xsi].dRowHeight
    .if SDWORD ptr eax > 0
      sub eax, CRect.right
    .else
      neg eax
    .endif
    .if SDWORD ptr eax > ecx
      inc ebx
    .endif
  .endif
  .if ebx != [xsi].dOutside
    mov [xsi].dOutside, ebx
    .if ebx != FALSE
      OCall xsi.MoveTab, [xsi].dCurSel, [xsi].dStartIndex
    .else
      mov ebx, [xsi].dCurSel
      OCall xsi.SendTabNotify, NDTN_DRAG, ebx, [xsi].dStartIndex, NDTD_LEAVE
      xor ebx, ebx
    .endif
  .endif
  .if ebx != FALSE
    mov eax, [xsi].dCurSel
    inc eax
    mov [xsi].dPressedPart, eax
    mov [xsi].dHotPart, eax
    OCall xsi.Invalidate
    mov ebx, [xsi].dCurSel
    OCall xsi.SendTabNotify, NDTN_DRAG, ebx, [xsi].dStartIndex, NDTD_MOVE ;Last call
    ExitMethod
  .endif

  ;New position, not outside of the room
  mov xdi, $OCall(xsi.GetItem, [xsi].dCurSel)
  m2m sdWidth, [xdi].NEO_ITEM.sdSize, eax
  mov eax, sdX
  sub eax, [xsi].sdGrab
  mov ecx, [xsi].sdTotal
  sMin ecx, [xsi].sdRoom, ecx
  sub ecx, sdWidth
  sMin eax, ecx, eax
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov [xsi].sdDragPos, eax

  ;At a border: scroll
  .if [xsi].dListButton != FALSE
    mov ebx, $32($OCall(xsi.Scale, 8))
    mov eax, sdX
    .if SDWORD ptr eax < 0
      sub [xsi].sdScroll, ebx
    .elseif SDWORD ptr eax > [xsi].sdRoom
      add [xsi].sdScroll, ebx
    .endif
    mov eax, [xsi].sdTotal
    sub eax, [xsi].sdRoom
    sMin eax, [xsi].sdScroll, eax
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    mov [xsi].sdScroll, eax
  .endif

  ;Over the middle of a neighbour: change places
  .while TRUE
    m2m dIndex, [xsi].dCurSel, eax
    mov ebx, dIndex
    dec ebx
    .if SDWORD ptr ebx >= 0
      OCall xsi.GetItem, ebx
      mov ecx, [xax].NEO_ITEM.sdSize
      sar ecx, 1
      add ecx, [xax].NEO_ITEM.sdPos
      sub ecx, [xsi].sdScroll
      .if SDWORD ptr ecx > [xsi].sdDragPos
        OCall xsi.MoveTab, dIndex, ebx
        .continue
      .endif
    .endif
    mov ebx, dIndex
    inc ebx
    .if ebx < [xsi].Items.dCount
      OCall xsi.GetItem, ebx
      mov ecx, [xax].NEO_ITEM.sdSize
      sar ecx, 1
      add ecx, [xax].NEO_ITEM.sdPos
      sub ecx, [xsi].sdScroll
      mov eax, [xsi].sdDragPos
      add eax, sdWidth
      .if SDWORD ptr eax > ecx
        OCall xsi.MoveTab, dIndex, ebx
        .continue
      .endif
    .endif
    .break
  .endw
  mov eax, [xsi].dCurSel
  inc eax
  mov [xsi].dPressedPart, eax
  mov [xsi].dHotPart, eax
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.PartPress
; Purpose:    A part was pressed. A tab is selected at once, buttons react when they are released.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing. The object can be destroyed.

Method NeoDocTab.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  mov ebx, dPart
  .if ebx < NDT_CLOSE
    dec ebx
    .if [xsi].dListButton != FALSE
      OCall xsi.ShowItem, ebx                           ;Now, because it can scroll
    .endif
    OCall xsi.GetItemRect, ebx, addr Rct
    mov eax, sdX
    mov [xsi].PressPnt.x, eax
    sub eax, Rct.left
    mov ecx, [xsi].sdRoom
    mov [xsi].sdGrab, eax
    m2m [xsi].PressPnt.y, sdY, eax
    m2z [xsi].dDragging
    OCall xsi.Select, ebx                               ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.PartRelease
; Purpose:    A part was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over it.
; Return:     Nothing. The object can be destroyed.

Method NeoDocTab.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  .if [xsi].dDragging != FALSE
    OCall xsi.EndDrag
  .elseif dInside != FALSE
    mov ebx, dPart
    .if ebx == NDT_ADD
      OCall xsi.SendTabNotify, NDTN_ADD, 0, 0, 0
    .elseif ebx == NDT_LIST
      OCall xsi.ShowList
    .elseif ebx & NDT_CLOSE
      and ebx, not NDT_CLOSE
      dec ebx
      OCall xsi.CloseTab, ebx
    .else
      OCall xsi.SendNotify, NULL, NM_CLICK              ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.SendTabNotify
; Purpose:    Send a notification to the parent.
; Arguments:  Arg1: NDTN_xxx.
;             Arg2: Index.
;             Arg3: Old index.
;             Arg4: NDTD_xxx.
; Return:     eax = Result of the parent. The object can be destroyed.

Method NeoDocTab.SendTabNotify,, dCode:DWORD, dIndex:DWORD, dOldIndex:DWORD, dAction:DWORD
  local Info:NEO_DTAB_NOTIFY

  m2m Info.dIndex, dIndex, eax
  m2m Info.dOldIndex, dOldIndex, eax
  m2m Info.dAction, dAction, eax
  invoke GetCursorPos, addr Info.Pnt
  SetObject xcx
  OCall xcx.SendNotify, addr Info, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.SetItemState
; Purpose:    Set the state of a tab.
; Arguments:  Arg1: Index.
;             Arg2: NDTI_xxx.
; Return:     eax = TRUE if succeeded.

Method NeoDocTab.SetItemState, uses xsi, dIndex:DWORD, dState:DWORD
  SetObject xsi
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov ecx, dState
    .if ecx != [xax].NEO_ITEM.dState
      mov [xax].NEO_ITEM.dState, ecx
      OCall xsi.ItemsChanged
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.ShowItem
; Purpose:    Scroll until a tab is completely visible.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoDocTab.ShowItem, uses xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov ecx, [xax].NEO_ITEM.sdPos
    mov edx, ecx
    add edx, [xax].NEO_ITEM.sdSize
    sub edx, [xsi].sdRoom                               ;Smallest and largest position
    mov eax, [xsi].sdScroll
    .if SDWORD ptr eax < edx
      mov eax, edx
    .endif
    .if SDWORD ptr eax > ecx
      mov eax, ecx
    .endif
    .if SDWORD ptr eax < 0
      xor eax, eax
    .endif
    .if eax != [xsi].sdScroll
      mov [xsi].sdScroll, eax
      OCall xsi.Invalidate
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.ShowList
; Purpose:    Show a menu with all tabs and select one.
; Arguments:  None.
; Return:     Nothing. The object can be destroyed.

Method NeoDocTab.ShowList, uses xbx xdi xsi
  local hList:HMENU, Rct:RECT, hControl:HWND, dFlags:DWORD

  SetObject xsi
  OCall xsi.GetToolRect, NDT_LIST, addr Rct
  .if eax == FALSE
    ExitMethod
  .endif
  m2m hControl, [xsi].hWnd, xax
  mov hList, $invoke(CreatePopupMenu)
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    mov dFlags, MF_STRING
    .if ebx == [xsi].dCurSel
      or dFlags, MF_CHECKED
    .endif
    mov xdi, $OCall(xsi.GetItem, ebx)
    inc ebx
    invoke AppendMenu, hList, dFlags, xbx, addr [xdi + sizeof(NEO_ITEM)]
  .endw
  invoke MapWindowPoints, hControl, 0, addr Rct, 2
  DCall hControl::NeoPopupMenu.Track, [xsi].pTheme, hList, Rct.left, Rct.bottom
  mov ebx, eax
  invoke DestroyMenu, hList
  invoke IsWindow, hControl
  .if eax != FALSE && ebx != 0
    and ebx, 0FFFFh
    dec ebx
    OCall xsi.Select, ebx                               ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoDocTab.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoDocTabClass, $MethodAddr(NeoDocTab.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDocTab.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoDocTab.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoDocTabID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
