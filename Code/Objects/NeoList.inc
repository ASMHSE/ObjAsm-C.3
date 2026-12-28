; ==================================================================================================
; Title:      NeoList.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoList objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoListClass, "OAC_NeoList"
else
  externdef szNeoListClass:CHR                              ;Defined in the object library
endif

DEF_NEOLIST           textequ <DEF_NEOCONTROL>
NEO_LIST_SEARCH_LEN   equ   32                          ;Buffer for the typed characters


; --------------------------------------------------------------------------------------------------
; Object:     NeoList
; Purpose:    Implement a list box with single or multiple selection.
; Notes:      - It works like the list box of Windows. Messages: LB_ADDSTRING, LB_INSERTSTRING,
;               LB_DELETESTRING, LB_RESETCONTENT, LB_GETCOUNT, LB_GETCURSEL, LB_SETCURSEL, LB_GETTEXT,
;               LB_GETTEXTLEN, LB_GETITEMDATA, LB_SETITEMDATA, LB_FINDSTRING, LB_FINDSTRINGEXACT,
;               LB_SELECTSTRING, LB_GETTOPINDEX, LB_SETTOPINDEX, LB_GETITEMHEIGHT, LB_SETITEMHEIGHT,
;               LB_GETITEMRECT, LB_ITEMFROMPOINT, LB_GETCARETINDEX, LB_SETCARETINDEX,
;               LB_GETANCHORINDEX, LB_SETANCHORINDEX, LB_GETHORIZONTALEXTENT, LB_SETHORIZONTALEXTENT,
;               LB_SETTABSTOPS, LB_GETLISTBOXINFO and LB_INITSTORAGE.
;             - LB_ADDSTRING appends, with LBS_SORT it sorts.
;             - LBS_MULTIPLESEL and LBS_EXTENDEDSEL: several items can be selected. Then LB_GETSEL,
;               LB_SETSEL, LB_GETSELCOUNT, LB_GETSELITEMS, LB_SELITEMRANGE and LB_SELITEMRANGEEX are for
;               the selection, dCurSel is the item with the focus. LBS_NOSEL: nothing can be selected.
;             - LB_SETITEMHEIGHT is for all items, in pixels. 0 calculates the height again.
;             - LBS_USETABSTOPS shows tabs. WS_HSCROLL shows a scrollbar if the text is wider than the
;               list, the application sets the width with LB_SETHORIZONTALEXTENT.
;             - LBS_MULTICOLUMN, LBS_NODATA and the owner draw styles don't exist.
;             - With LBS_NOTIFY the parent gets WM_COMMAND with LBN_SELCHANGE, LBN_DBLCLK, LBN_SETFOCUS
;               and LBN_KILLFOCUS, with LBS_WANTKEYBOARDINPUT it gets WM_VKEYTOITEM.
;             - The scrollbar is a NeoScrollBar. It is only visible if it is needed.
;             - Mouse: click, drag and wheel. Touch: a tap selects, dragging scrolls.
;             - Keyboard: arrows, Page Up, Page Down, Home, End and the first characters of an item.
;               LBS_MULTIPLESEL: Space selects. LBS_EXTENDEDSEL: Shift selects a range, Ctrl moves the
;               focus only, Ctrl + Space selects.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoList", LBS_NOTIFY | WS_TABSTOP, x, y, w, h

NEO_LIST_SELECTED     equ   BIT31                       ;NEO_ITEM.dState, only with multiple selection
NEO_LIST_MOVE         equ   BIT15                       ;NeoList.UserSelect: the keyboard moves the focus

Object NeoList, NeoListID, NeoItems
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    GetItemRect,    DWORD, PRECT
  RedefineMethod    Layout
  RedefineMethod    NotifyParent
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnSetFocus,     WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    Select,         DWORD
  RedefineMethod    ShowItem,       DWORD
  StaticMethod      GetKeys
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     FindExact,      DWORD, PSTRING
  VirtualMethod     FindItem,       DWORD, PSTRING
  VirtualMethod     GetItemHeight
  VirtualMethod     GetListRect,    PRECT
  VirtualMethod     GetPageSize
  VirtualMethod     IsMultiSel
  VirtualMethod     IsSelected,     DWORD
  VirtualMethod     PaintImage,     DWORD, PRECT
  VirtualMethod     PaintItem,      DWORD, PRECT
  VirtualMethod     PaintItemText,  PSTRING, PRECT
  VirtualMethod     SelectRange,    DWORD, DWORD, DWORD
  VirtualMethod     SetCaretItem,   DWORD
  VirtualMethod     SetOffset,      SDWORD
  VirtualMethod     SetTopItem,     SDWORD
  VirtualMethod     UserSelect,     DWORD, DWORD

  VirtualEvent      OnChar,         WM_CHAR
  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnGetText,      LB_GETTEXT, LB_GETTEXTLEN
  VirtualEvent      OnGetData,      LB_GETITEMDATA
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnHScroll,      WM_HSCROLL
  VirtualEvent      OnMouseHWheel,  WM_MOUSEHWHEEL
  VirtualEvent      OnListAdd,      LB_ADDSTRING
  VirtualEvent      OnListDelete,   LB_DELETESTRING
  VirtualEvent      OnListFind,     LB_FINDSTRING
  VirtualEvent      OnListFindEx,   LB_FINDSTRINGEXACT
  VirtualEvent      OnListFromPoint,LB_ITEMFROMPOINT
  VirtualEvent      OnListGetAnchor,LB_GETANCHORINDEX
  VirtualEvent      OnListGetCaret, LB_GETCARETINDEX
  VirtualEvent      OnListGetCount, LB_GETCOUNT
  VirtualEvent      OnListGetExtent,LB_GETHORIZONTALEXTENT
  VirtualEvent      OnListGetHeight,LB_GETITEMHEIGHT
  VirtualEvent      OnListGetInfo,  LB_GETLISTBOXINFO
  VirtualEvent      OnListGetItems, LB_GETSELITEMS, LB_GETSELCOUNT
  VirtualEvent      OnListGetRect,  LB_GETITEMRECT
  VirtualEvent      OnListGetSel,   LB_GETCURSEL
  VirtualEvent      OnListGetState, LB_GETSEL
  VirtualEvent      OnListGetTop,   LB_GETTOPINDEX
  VirtualEvent      OnListInsert,   LB_INSERTSTRING
  VirtualEvent      OnListReset,    LB_RESETCONTENT
  VirtualEvent      OnListSelRange, LB_SELITEMRANGE
  VirtualEvent      OnListSelRangeEx,LB_SELITEMRANGEEX
  VirtualEvent      OnListSelString,LB_SELECTSTRING
  VirtualEvent      OnListSetAnchor,LB_SETANCHORINDEX
  VirtualEvent      OnListSetCaret, LB_SETCARETINDEX
  VirtualEvent      OnListSetExtent,LB_SETHORIZONTALEXTENT
  VirtualEvent      OnListSetHeight,LB_SETITEMHEIGHT
  VirtualEvent      OnListSetSel,   LB_SETCURSEL
  VirtualEvent      OnListSetState, LB_SETSEL
  VirtualEvent      OnListSetTabs,  LB_SETTABSTOPS
  VirtualEvent      OnListSetTop,   LB_SETTOPINDEX
  VirtualEvent      OnListStorage,  LB_INITSTORAGE
  VirtualEvent      OnMouseWheel,   WM_MOUSEWHEEL
  VirtualEvent      OnSetData,      LB_SETITEMDATA
  VirtualEvent      OnVScroll,      WM_VSCROLL

  Embed             ScrollBar,      NeoScrollBar
  Embed             HorzBar,        NeoScrollBar
  DefineVariable    dTopItem,       DWORD,      0       ;First visible item
  DefineVariable    dItemHeight,    DWORD,      0       ;Used by the last Layout
  DefineVariable    dBarWidth,      DWORD,      0       ;0 = no scrollbar
  DefineVariable    dHorzHeight,     DWORD,      0       ;0 = no horizontal scrollbar
  DefineVariable    dUserHeight,    DWORD,      0       ;LB_SETITEMHEIGHT, 0 = calculated
  DefineVariable    dExtent,        DWORD,      0       ;LB_SETHORIZONTALEXTENT
  DefineVariable    sdOffset,       SDWORD,     0       ;Horizontal scroll position
  DefineVariable    dAnchor,        DWORD,      NEO_NOITEM ;Start of a range
  DefineVariable    pTabStops,      POINTER,    NULL    ;LB_SETTABSTOPS, dialog units
  DefineVariable    dTabStops,      DWORD,      0
  DefineVariable    sdDragY,        SDWORD,     0       ;Touch: position at the start
  DefineVariable    dDragTop,       DWORD,      0       ;Touch: dTopItem at the start
  DefineVariable    dPanning,       DWORD,      FALSE   ;Touch: the finger scrolls
  DefineVariable    sdWheelH,       SDWORD,     0       ;Rest of the horizontal wheel
  DefineVariable    sdWheel,        SDWORD,     0       ;Rest of the wheel movement
  DefineVariable    dClickItem,     DWORD,      NEO_NOITEM ;Last click, to find a double click
  DefineVariable    dLastClick,     DWORD,      0
  DefineVariable    dSearchTime,    DWORD,      0       ;Last typed character
  DefineVariable    cSearch,        CHR,        NEO_LIST_SEARCH_LEN dup(0)

  RedefineVariable  pClassName,     offset szNeoListClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_LIST_RING         equ   3                           ;Space for the focus ring at 96 DPI
NEO_LIST_PADDING      equ   10                          ;Space beside the text at 96 DPI
NEO_LIST_ITEM_MOUSE   equ   26                          ;Smallest height of an item
NEO_LIST_ITEM_TOUCH   equ   44
NEO_LIST_PAN          equ   8                           ;Way until a finger scrolls
NEO_LIST_SEARCH       equ   1000                        ;[ms] Pause that starts a new search
NEO_LIST_TABS         equ   32                          ;Largest number of tab stops

CStr szNeoListLetters, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoList.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_OK, NAR_INVALID or the part for NAX_NEXTSEL.


Method NeoList.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  OCall xsi.IsMultiSel
  mov ebx, sdValue
  .if eax != FALSE && dAction == NAX_NEXTSEL
    .while ebx < [xsi].Items.dCount
      OCall xsi.IsSelected, ebx
      inc ebx
      .if eax != FALSE
        mov eax, ebx
        ExitMethod
      .endif
    .endw
    xor eax, eax
  .elseif eax != FALSE && ebx != 0 && ebx <= [xsi].Items.dCount && \
          (dAction == NAX_ADDSEL || dAction == NAX_REMOVESEL)
    dec ebx
    xor eax, eax
    .if dAction == NAX_ADDSEL
      inc eax
    .endif
    OCall xsi.SelectRange, ebx, ebx, eax
    .if eax != FALSE
      OCall xsi.NotifyParent                            ;Last call, it can destroy the object
    .endif
    mov eax, NAR_OK
  .else
    ACall xsi.DoAccess, dAction, sdValue
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.Done
; Purpose:    Finalize the NeoList object.
; Arguments:  None.
; Return:     Nothing.

Method NeoList.Done, uses xsi
  SetObject xsi
  OCall [xsi].HorzBar::NeoScrollBar.Done
  OCall [xsi].ScrollBar::NeoScrollBar.Done
  .if [xsi].pTabStops != NULL
    MemFree [xsi].pTabStops
    m2z [xsi].pTabStops
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.FindExact
; Purpose:    Find the next item with a text. The case is ignored.
; Arguments:  Arg1: Index of the item before the first one to compare, NEO_NOITEM = from the beginning.
;             Arg2: -> Text.
; Return:     eax = Index or NEO_NOITEM.

Method NeoList.FindExact, uses xbx xdi xsi, dStart:DWORD, pText:PSTRING
  SetObject xsi
  mov ebx, dStart
  mov edi, [xsi].Items.dCount
  .while edi != 0
    dec edi
    inc ebx
    .if ebx >= [xsi].Items.dCount
      xor ebx, ebx
    .endif
    OCall xsi.GetItem, ebx
    add xax, sizeof(NEO_ITEM)
    invoke lstrcmpi, xax, pText
    .if eax == 0
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  mov eax, NEO_NOITEM
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.FindItem
; Purpose:    Find the next item that starts with a text. The case is ignored, the search starts again at
;             the first item.
; Arguments:  Arg1: Index of the item before the first one to compare, NEO_NOITEM = from the beginning.
;             Arg2: -> Text.
; Return:     eax = Index or NEO_NOITEM.

Method NeoList.FindItem, uses xbx xdi xsi, dStart:DWORD, pText:PSTRING
  local dLength:DWORD

  SetObject xsi
  mov dLength, $32($invoke(StrLength, pText))
  mov ebx, dStart
  mov edi, [xsi].Items.dCount
  .while edi != 0
    dec edi
    inc ebx
    .if ebx >= [xsi].Items.dCount
      xor ebx, ebx
    .endif
    OCall xsi.GetItem, ebx
    add xax, sizeof(NEO_ITEM)
    invoke StrCIComp, xax, pText, dLength
    .if eax == 0
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  mov eax, NEO_NOITEM
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetAccess
; Purpose:    Describe the control or an item for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.


Method NeoList.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  OCall xsi.IsMultiSel
  .if eax != FALSE
    .if [xbx].NEO_ACCESS_INFO.dPart == 0
      BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_MULTISELECT
    .else
      mov eax, [xbx].NEO_ACCESS_INFO.dPart
      dec eax
      OCall xsi.IsSelected, eax
      .if eax != FALSE
        mov eax, BST_CHECKED
      .endif
      mov [xbx].NEO_ACCESS_INFO.sdValue, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetIdealSize
; Purpose:    Return a size with room for 6 items.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoList.GetIdealSize, uses xbx xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  mov [xbx].POINT.x, $32($OCall(xsi.Scale, 180))
  OCall xsi.GetItemHeight
  lea eax, [eax + 2*eax]
  shl eax, 1
  mov [xbx].POINT.y, eax
  OCall xsi.Scale, 2*(NEO_LIST_RING + 1)
  add [xbx].POINT.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetItemHeight
; Purpose:    Return the height of an item for the font, the DPI and the touch mode.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoList.GetItemHeight, uses xbx xsi
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  .if [xsi].dUserHeight != 0
    mov eax, [xsi].dUserHeight
    ExitMethod
  .endif
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, NEO_LIST_ITEM_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NEO_LIST_ITEM_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  OCall xsi.Scale, 6
  add eax, TM.tmHeight
  uMax eax, ebx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetItemRect
; Purpose:    Return the visible area of an item.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the item is visible.

Method NeoList.GetItemRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local sdBottom:SDWORD

  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetListRect, xbx
  m2m sdBottom, [xbx].RECT.bottom, eax
  mov eax, dIndex
  mov ecx, [xsi].dItemHeight
  .if eax >= [xsi].dTopItem && eax < [xsi].Items.dCount && ecx != 0
    sub eax, [xsi].dTopItem
    mul ecx
    .if edx == 0 && SDWORD ptr eax >= 0
      add eax, [xbx].RECT.top
      mov [xbx].RECT.top, eax
      add eax, [xsi].dItemHeight
      sMin eax, sdBottom, eax
      mov [xbx].RECT.bottom, eax
      .if SDWORD ptr eax > [xbx].RECT.top
        mov eax, TRUE
        ExitMethod
      .endif
    .endif
  .endif
  invoke MemZero, xbx, sizeof(RECT)
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetKeys
; Purpose:    Return the state of the keys that change a selection.
; Arguments:  None.
; Return:     eax = MK_SHIFT and MK_CONTROL.


Method NeoList.GetKeys, uses xbx
  xor ebx, ebx
  invoke GetKeyState, VK_SHIFT
  .if eax & 8000h
    or ebx, MK_SHIFT
  .endif
  invoke GetKeyState, VK_CONTROL
  .if eax & 8000h
    or ebx, MK_CONTROL
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetListRect
; Purpose:    Return the area of the items, without the scrollbars.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     Nothing.


Method NeoList.GetListRect, uses xbx xdi xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  OCall xsi.Scale, -(NEO_LIST_RING + 1)
  mov edi, eax
  GrowRect [xbx].RECT, edi
  mov eax, [xsi].dBarWidth
  sub [xbx].RECT.right, eax
  mov eax, [xsi].dHorzHeight
  sub [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.GetPageSize
; Purpose:    Return the number of items that are completely visible, at least 1.
; Arguments:  None.
; Return:     eax = Number of items.

Method NeoList.GetPageSize, uses xsi
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetListRect, addr Rct
  mov eax, Rct.bottom
  sub eax, Rct.top
  mov ecx, [xsi].dItemHeight
  .if SDWORD ptr eax < ecx || ecx == 0
    mov eax, 1
  .else
    xor edx, edx
    div ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.IsMultiSel
; Purpose:    Check if several items can be selected.
; Arguments:  None.
; Return:     eax = TRUE or FALSE.


Method NeoList.IsMultiSel
  SetObject xcx
  xor eax, eax
  .if [xcx].dStyle & (LBS_MULTIPLESEL or LBS_EXTENDEDSEL)
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.IsSelected
; Purpose:    Check if an item is selected.
; Arguments:  Arg1: Index.
; Return:     eax = TRUE or FALSE.


Method NeoList.IsSelected, uses xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.IsMultiSel
  .if eax == FALSE
    xor eax, eax
    mov ecx, dIndex
    .if ecx == [xsi].dCurSel && ecx != NEO_NOITEM
      inc eax
    .endif
  .else
    OCall xsi.GetItem, dIndex
    .if xax != NULL
      mov eax, [xax].NEO_ITEM.dState
      shr eax, 31                                       ;NEO_LIST_SELECTED
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.Layout
; Purpose:    Arrange the scrollbar.
; Arguments:  None.
; Return:     Nothing.

Method NeoList.Layout, uses xbx xsi
  local Rct:RECT, BarSize:POINT, ScrInfo:SCROLLINFO, sdPosX:SDWORD, sdHeight:SDWORD, sdWidth:SDWORD

  SetObject xsi
  .if [xsi].ScrollBar.hWnd != 0
    mov [xsi].dItemHeight, $32($OCall(xsi.GetItemHeight))
    m2z [xsi].dBarWidth
    m2z [xsi].dHorzHeight
    .if ([xsi].dStyle & WS_HSCROLL) && [xsi].dExtent != 0
      OCall [xsi].ScrollBar::NeoScrollBar.GetIdealSize, addr BarSize
      OCall xsi.GetListRect, addr Rct
      mov ebx, Rct.right
      sub ebx, Rct.left
      OCall xsi.GetPageSize
      .if eax < [xsi].Items.dCount
        sub ebx, BarSize.x
      .endif
      .if SDWORD ptr ebx < [xsi].dExtent
        OCall [xsi].HorzBar::NeoScrollBar.GetIdealSize, addr BarSize
        m2m [xsi].dHorzHeight, BarSize.y, eax
      .endif
    .endif
    mov ScrInfo.nPage, $32($OCall(xsi.GetPageSize))
    m2z [xsi].dBarWidth
    .if eax < [xsi].Items.dCount
      invoke GetClientRect, [xsi].hWnd, addr Rct
      OCall [xsi].ScrollBar::NeoScrollBar.GetIdealSize, addr BarSize
      m2m [xsi].dBarWidth, BarSize.x, eax
      mov ebx, $32($OCall(xsi.Scale, NEO_LIST_RING + 1))
      mov eax, Rct.right
      sub eax, ebx
      sub eax, BarSize.x
      mov sdPosX, eax
      mov eax, Rct.bottom
      sub eax, ebx
      sub eax, ebx
      sub eax, [xsi].dHorzHeight
      sMax eax, 0, eax
      mov sdHeight, eax
      invoke SetWindowPos, [xsi].ScrollBar.hWnd, NULL, sdPosX, ebx, BarSize.x, sdHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
      mov ScrInfo.cbSize, sizeof(SCROLLINFO)
      mov ScrInfo.fMask, SIF_RANGE or SIF_PAGE
      m2z ScrInfo.nMin
      mov eax, [xsi].Items.dCount
      dec eax
      mov ScrInfo.nMax, eax
      invoke SetScrollInfo, [xsi].ScrollBar.hWnd, SB_CTL, addr ScrInfo, TRUE
    .else
      invoke ShowWindow, [xsi].ScrollBar.hWnd, SW_HIDE
    .endif
    .if [xsi].dHorzHeight != 0
      OCall xsi.GetListRect, addr Rct
      mov eax, Rct.right
      sub eax, Rct.left
      sMax eax, 0, eax
      mov sdWidth, eax
      invoke SetWindowPos, [xsi].HorzBar.hWnd, NULL, Rct.left, Rct.bottom, sdWidth, [xsi].dHorzHeight, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
      mov ScrInfo.cbSize, sizeof(SCROLLINFO)
      mov ScrInfo.fMask, SIF_RANGE or SIF_PAGE
      m2z ScrInfo.nMin
      mov eax, [xsi].dExtent
      dec eax
      mov ScrInfo.nMax, eax
      m2m ScrInfo.nPage, sdWidth, eax
      invoke SetScrollInfo, [xsi].HorzBar.hWnd, SB_CTL, addr ScrInfo, TRUE
    .else
      invoke ShowWindow, [xsi].HorzBar.hWnd, SW_HIDE
    .endif
    OCall xsi.SetOffset, [xsi].sdOffset
    OCall xsi.SetTopItem, [xsi].dTopItem
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.NotifyParent
; Purpose:    Tell the parent that the user has selected another item.
; Arguments:  None.
; Return:     Nothing.

Method NeoList.NotifyParent
  SetObject xcx
  .ifBitSet [xcx].dStyle, LBS_NOTIFY
    OCall xcx.SendCommand, LBN_SELCHANGE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnChar
; Purpose:    Event procedure for WM_CHAR message. Select the item that starts with the typed characters.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoList.OnChar, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local cChar[4]:CHR

  SetObject xsi
  OCall xsi.IsMultiSel
  .if eax != FALSE && wParam == ' '                     ;OnKeyDown has done it
    xor eax, eax
    ExitMethod
  .endif
  .if wParam >= ' '
    movzx eax, wParam.DOUBLEWORD.LoWrd
    mov DWORD ptr cChar, eax                            ;Character and terminating zero
    mov edi, $32($invoke(GetMessageTime))
    mov ecx, edi
    sub ecx, [xsi].dSearchTime
    mov [xsi].dSearchTime, edi
    .if ecx > NEO_LIST_SEARCH
      mov [xsi].cSearch[0], 0
    .endif
    ;The same character again goes to the next item, more characters refine the search
    mov ebx, [xsi].dCurSel
    invoke StrComp, addr [xsi].cSearch, addr cChar
    .if eax != 0
      .if [xsi].cSearch[0] != 0 && ebx != NEO_NOITEM
        dec ebx                                         ;Start with the current item
      .endif
      invoke StrLength, addr [xsi].cSearch
      .if eax < NEO_LIST_SEARCH_LEN - 1
        invoke StrCat, addr [xsi].cSearch, addr cChar
      .endif
    .endif
    OCall xsi.FindItem, ebx, addr [xsi].cSearch
    .if eax != NEO_NOITEM
      OCall xsi.Select, eax                             ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoList.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  or eax, WS_CLIPCHILDREN
  invoke SetWindowLongPtr, [xsi].hWnd, GWL_STYLE, xax
  mov [xsi].dBackColor, NTC_WINDOW
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, SBS_VERT
  OCall [xsi].ScrollBar::NeoScrollBar.Init, xsi, [xsi].hWnd, addr Def
  invoke ShowWindow, [xsi].ScrollBar.hWnd, SW_HIDE
  mov Def.dStyle, SBS_HORZ
  OCall [xsi].HorzBar::NeoScrollBar.Init, xsi, [xsi].hWnd, addr Def
  invoke ShowWindow, [xsi].HorzBar.hWnd, SW_HIDE
  OCall xsi.Layout
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoList.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS or DLGC_WANTCHARS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnGetText
; Purpose:    Event procedure for LB_GETTEXT and LB_GETTEXTLEN messages.
; Arguments:  Arg1: First message parameter, index.
;             Arg2: Second message parameter, -> buffer for LB_GETTEXT.
; Return:     eax = Length of the text or LB_ERR.

Method NeoList.OnGetText, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItem, DWORD ptr wParam
  .if xax == NULL
    mov eax, LB_ERR
  .else
    lea xbx, [xax + sizeof(NEO_ITEM)]
    .if lParam != 0                                     ;0 for LB_GETTEXTLEN
      invoke StrCopy, PSTRING ptr lParam, xbx
    .endif
    invoke StrLength, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnGetData
; Purpose:    Event procedure for LB_GETITEMDATA message.
; Arguments:  Arg1: First message parameter, index.
;             Arg2: Second message parameter.
; Return:     xax = Value or LB_ERR.

Method NeoList.OnGetData,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItem, DWORD ptr wParam
  .if xax == NULL
    mov xax, LB_ERR
  .else
    mov xax, [xax].NEO_ITEM.xData
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnHScroll
; Purpose:    Event procedure for WM_HSCROLL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. It comes from the horizontal scrollbar.


Method NeoList.OnHScroll, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local ScrInfo:SCROLLINFO, Rct:RECT

  SetObject xsi
  OCall xsi.GetListRect, addr Rct
  mov edi, Rct.right
  sub edi, Rct.left                                     ;Page
  mov ebx, $32($OCall(xsi.Scale, 16))
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == SB_LINELEFT
    neg ebx
    add ebx, [xsi].sdOffset
  .elseif eax == SB_LINERIGHT
    add ebx, [xsi].sdOffset
  .elseif eax == SB_PAGELEFT
    mov ebx, [xsi].sdOffset
    sub ebx, edi
  .elseif eax == SB_PAGERIGHT
    mov ebx, [xsi].sdOffset
    add ebx, edi
  .elseif eax == SB_LEFT
    xor ebx, ebx
  .elseif eax == SB_RIGHT
    mov ebx, [xsi].dExtent                              ;SetOffset limits it
  .elseif eax == SB_THUMBTRACK || eax == SB_THUMBPOSITION
    mov ScrInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrInfo.fMask, SIF_TRACKPOS
    invoke GetScrollInfo, [xsi].HorzBar.hWnd, SB_CTL, addr ScrInfo
    mov ebx, ScrInfo.nTrackPos
  .else
    mov ebx, [xsi].sdOffset
  .endif
  OCall xsi.SetOffset, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoList.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitSet [xsi].dStyle, LBS_WANTKEYBOARDINPUT
    movzx ebx, WORD ptr [xsi].dCurSel
    shl ebx, 16
    mov bx, WORD ptr wParam
    invoke GetParent, [xsi].hWnd
    mov xdi, xax
    invoke SendMessage, xdi, WM_VKEYTOITEM, xbx, [xsi].hWnd
    .if SDWORD ptr eax >= 0
      OCall xsi.Select, eax                             ;Last call, it can destroy the object
      xor eax, eax
      ExitMethod
    .elseif eax == -2                                   ;The parent has done it
      xor eax, eax
      ExitMethod
    .endif
  .endif
  mov edi, [xsi].Items.dCount
  .if edi != 0
    dec edi                                             ;Last item
    mov ebx, [xsi].dCurSel
    mov eax, DWORD ptr wParam
    .if [xsi].dHorzHeight != 0 && (eax == VK_LEFT || eax == VK_RIGHT)
      mov edi, 1
      .if eax == VK_LEFT
        neg edi
      .endif
      OCall xsi.Scale, 16
      imul edi, eax
      add edi, [xsi].sdOffset
      OCall xsi.SetOffset, edi
      xor eax, eax
      ExitMethod
    .endif
    .if eax == VK_SPACE
      OCall xsi.IsMultiSel
      .if eax != FALSE
        sMax ebx, 0, ebx
        OCall NULL::NeoList.GetKeys
        OCall xsi.UserSelect, ebx, eax                  ;Last call, it can destroy the object
      .endif
      xor eax, eax
      ExitMethod
    .endif
    .if eax == VK_HOME
      xor ebx, ebx
    .elseif eax == VK_END
      mov ebx, edi
    .elseif eax == VK_UP || eax == VK_LEFT
      dec ebx
    .elseif eax == VK_DOWN || eax == VK_RIGHT
      inc ebx
    .elseif eax == VK_PRIOR
      OCall xsi.GetPageSize
      sub ebx, eax
    .elseif eax == VK_NEXT
      OCall xsi.GetPageSize
      add ebx, eax
    .else
      xor eax, eax
      ExitMethod
    .endif
    sMax ebx, 0, ebx
    sMin ebx, edi, ebx
    OCall xsi.IsMultiSel
    .if eax != FALSE
      OCall NULL::NeoList.GetKeys
      or eax, NEO_LIST_MOVE
      OCall xsi.UserSelect, ebx, eax                    ;Last call, it can destroy the object
    .else
      OCall xsi.Select, ebx                             ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoList.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnKillFocus, wParam, lParam
  .ifBitSet [xsi].dStyle, LBS_NOTIFY
    OCall xsi.SendCommand, LBN_KILLFOCUS                ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListAdd
; Purpose:    Event procedure for LB_ADDSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR.

Method NeoList.OnListAdd, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, NEO_NOITEM                                   ;Append
  .ifBitSet [xsi].dStyle, LBS_SORT
    xor ebx, ebx
    .while ebx < [xsi].Items.dCount
      OCall xsi.GetItem, ebx
      add xax, sizeof(NEO_ITEM)
      invoke lstrcmpi, xax, PSTRING ptr lParam
      .break .if SDWORD ptr eax > 0
      inc ebx
    .endw
  .endif
  OCall xsi.InsertItem, ebx, PSTRING ptr lParam, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListDelete
; Purpose:    Event procedure for LB_DELETESTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items or LB_ERR.

Method NeoList.OnListDelete,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.DeleteItem, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListFind
; Purpose:    Event procedure for LB_FINDSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR.

Method NeoList.OnListFind,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FindItem, DWORD ptr wParam, PSTRING ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListFindEx
; Purpose:    Event procedure for LB_FINDSTRINGEXACT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR.

Method NeoList.OnListFindEx,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.FindExact, DWORD ptr wParam, PSTRING ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListFromPoint
; Purpose:    Event procedure for LB_ITEMFROMPOINT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the nearest item, high word = 1 if the point is outside of the list.


Method NeoList.OnListFromPoint, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT, sdX:SDWORD, sdY:SDWORD, dOutside:DWORD

  SetObject xsi
  OCall xsi.GetListRect, addr Rct
  movsx eax, WORD ptr lParam
  mov sdX, eax
  movsx eax, WORD ptr lParam[2]
  mov sdY, eax
  m2z dOutside
  mov eax, sdX
  mov ecx, sdY
  .if SDWORD ptr eax < Rct.left || SDWORD ptr eax >= Rct.right || \
      SDWORD ptr ecx < Rct.top || SDWORD ptr ecx >= Rct.bottom
    mov dOutside, 10000h
  .endif
  mov eax, sdY
  sub eax, Rct.top
  sMax eax, 0, eax
  mov ecx, [xsi].dItemHeight
  .if ecx != 0
    xor edx, edx
    div ecx
  .endif
  mov ebx, eax
  OCall xsi.GetPageSize
  dec eax
  .if dOutside != 0 && ebx > eax                        ;Below the list: the last visible item
    mov ebx, eax
  .endif
  add ebx, [xsi].dTopItem
  mov eax, [xsi].Items.dCount
  .if eax == 0
    mov eax, 1FFFFh                                     ;No items
    ExitMethod
  .endif
  dec eax
  .if ebx > eax
    mov ebx, eax
    mov dOutside, 10000h
  .endif
  movzx eax, bx
  or eax, dOutside
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetAnchor
; Purpose:    Event procedure for LB_GETANCHORINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the item where a range starts.


Method NeoList.OnListGetAnchor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dAnchor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetCaret
; Purpose:    Event procedure for LB_GETCARETINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the item with the focus.


Method NeoList.OnListGetCaret,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCurSel
  .if eax == NEO_NOITEM
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetCount
; Purpose:    Event procedure for LB_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items.

Method NeoList.OnListGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Items.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetExtent
; Purpose:    Event procedure for LB_GETHORIZONTALEXTENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width in pixels.


Method NeoList.OnListGetExtent,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dExtent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetHeight
; Purpose:    Event procedure for LB_GETITEMHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height of an item in pixels.


Method NeoList.OnListGetHeight, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetItemHeight
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetInfo
; Purpose:    Event procedure for LB_GETLISTBOXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items in a column.


Method NeoList.OnListGetInfo, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetPageSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetItems
; Purpose:    Event procedure for LB_GETSELITEMS and LB_GETSELCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of selected items, LB_ERR without multiple selection.


Method NeoList.OnListGetItems, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dCount:DWORD, dLimit:DWORD

  SetObject xsi
  OCall xsi.IsMultiSel
  .if eax == FALSE
    mov eax, LB_ERR
    ExitMethod
  .endif
  mov dLimit, -1
  .if lParam != 0                                       ;0 for LB_GETSELCOUNT
    m2m dLimit, DWORD ptr wParam, eax
  .endif
  mov xdi, lParam
  m2z dCount
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    mov eax, dCount
    .break .if eax >= dLimit
    OCall xsi.IsSelected, ebx
    .if eax != FALSE
      .if xdi != NULL
        mov DWORD ptr [xdi], ebx
        add xdi, sizeof(DWORD)
      .endif
      inc dCount
    .endif
    inc ebx
  .endw
  mov eax, dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetRect
; Purpose:    Event procedure for LB_GETITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the item is visible, LB_ERR if the index is wrong.


Method NeoList.OnListGetRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  mov xbx, lParam
  OCall xsi.GetListRect, xbx
  mov eax, DWORD ptr wParam
  .if eax >= [xsi].Items.dCount
    .if eax != 0
      invoke MemZero, xbx, sizeof(RECT)
    .else
      m2m [xbx].RECT.bottom, [xbx].RECT.top, eax
    .endif
    mov eax, LB_ERR
    ExitMethod
  .endif
  sub eax, [xsi].dTopItem
  imul eax, [xsi].dItemHeight
  add eax, [xbx].RECT.top
  mov [xbx].RECT.top, eax
  add eax, [xsi].dItemHeight
  mov [xbx].RECT.bottom, eax
  OCall xsi.GetItemRect, DWORD ptr wParam, addr Rct     ;Is it visible?
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetSel
; Purpose:    Event procedure for LB_GETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR.

Method NeoList.OnListGetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCurSel
  .if eax == NEO_NOITEM && ([xcx].dStyle & (LBS_MULTIPLESEL or LBS_EXTENDEDSEL))
    xor eax, eax                                        ;Item with the focus
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetState
; Purpose:    Event procedure for LB_GETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the item is selected, LB_ERR if the index is wrong.


Method NeoList.OnListGetState, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax >= [xsi].Items.dCount
    mov eax, LB_ERR
  .else
    OCall xsi.IsSelected, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListGetTop
; Purpose:    Event procedure for LB_GETTOPINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index.

Method NeoList.OnListGetTop,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dTopItem
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListInsert
; Purpose:    Event procedure for LB_INSERTSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR.

Method NeoList.OnListInsert,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.InsertItem, DWORD ptr wParam, PSTRING ptr lParam, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListReset
; Purpose:    Event procedure for LB_RESETCONTENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoList.OnListReset,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ResetItems
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSelRange
; Purpose:    Event procedure for LB_SELITEMRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, LB_ERR without multiple selection.


Method NeoList.OnListSelRange, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsMultiSel
  .if eax == FALSE
    mov eax, LB_ERR
  .else
    movzx eax, WORD ptr lParam
    movzx ebx, WORD ptr lParam[2]
    OCall xsi.SelectRange, eax, ebx, DWORD ptr wParam
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSelRangeEx
; Purpose:    Event procedure for LB_SELITEMRANGEEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, LB_ERR without multiple selection.


Method NeoList.OnListSelRangeEx, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsMultiSel
  .if eax == FALSE
    mov eax, LB_ERR
  .else
    xor ebx, ebx
    mov eax, DWORD ptr wParam
    .if eax <= DWORD ptr lParam                         ;First > last: deselect
      inc ebx
    .endif
    OCall xsi.SelectRange, DWORD ptr wParam, DWORD ptr lParam, ebx
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSelString
; Purpose:    Event procedure for LB_SELECTSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR. Like in Windows only for a single selection.


Method NeoList.OnListSelString, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, LB_ERR
  OCall xsi.IsMultiSel
  .if eax == FALSE
    mov ebx, $32($OCall(xsi.FindItem, DWORD ptr wParam, PSTRING ptr lParam))
    .if ebx != NEO_NOITEM
      OCall xsi.SetCurSel, ebx
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetAnchor
; Purpose:    Event procedure for LB_SETANCHORINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, LB_ERR if the index is wrong.


Method NeoList.OnListSetAnchor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax < [xcx].Items.dCount || eax == -1
    mov [xcx].dAnchor, eax
    xor eax, eax
  .else
    mov eax, LB_ERR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetCaret
; Purpose:    Event procedure for LB_SETCARETINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, LB_ERR if the index is wrong or without multiple selection.


Method NeoList.OnListSetCaret, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsMultiSel
  mov ecx, DWORD ptr wParam
  .if eax == FALSE || ecx >= [xsi].Items.dCount
    mov eax, LB_ERR
  .else
    OCall xsi.SetCaretItem, DWORD ptr wParam
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetExtent
; Purpose:    Event procedure for LB_SETHORIZONTALEXTENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoList.OnListSetExtent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax != [xsi].dExtent
    mov [xsi].dExtent, eax
    OCall xsi.Layout
    OCall xsi.Invalidate
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetHeight
; Purpose:    Event procedure for LB_SETITEMHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoList.OnListSetHeight, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, WORD ptr lParam
  mov [xsi].dUserHeight, eax
  OCall xsi.Layout
  OCall xsi.Invalidate
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetSel
; Purpose:    Event procedure for LB_SETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or LB_ERR.

Method NeoList.OnListSetSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsMultiSel
  .if eax != FALSE                                      ;Only for a single selection
    mov eax, LB_ERR
  .else
    mov eax, DWORD ptr wParam
    .if eax >= [xsi].Items.dCount && eax != -1
      mov eax, LB_ERR                                   ;The selection stays
    .else
      OCall xsi.SetCurSel, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetState
; Purpose:    Event procedure for LB_SETSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero, LB_ERR if the index is wrong or without multiple selection.


Method NeoList.OnListSetState, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsMultiSel
  mov ebx, DWORD ptr lParam
  .if eax == FALSE || (ebx >= [xsi].Items.dCount && ebx != -1)
    mov eax, LB_ERR
  .elseif ebx == -1                                     ;All items
    OCall xsi.SelectRange, 0, -1, DWORD ptr wParam
    xor eax, eax
  .else
    OCall xsi.SelectRange, ebx, ebx, DWORD ptr wParam
    .if DWORD ptr wParam != FALSE
      mov [xsi].dAnchor, ebx
      OCall xsi.SetCaretItem, ebx
    .endif
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetTabs
; Purpose:    Event procedure for LB_SETTABSTOPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoList.OnListSetTabs, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  xor eax, eax
  .ifBitSet [xsi].dStyle, LBS_USETABSTOPS
    mov ebx, DWORD ptr wParam
    uMin ebx, NEO_LIST_TABS, ebx
    .if [xsi].pTabStops != NULL
      MemFree [xsi].pTabStops
      m2z [xsi].pTabStops
    .endif
    m2z [xsi].dTabStops
    .if ebx != 0 && lParam != 0
      lea eax, [4*ebx]
      MemAlloc eax
      .if xax != NULL
        mov [xsi].pTabStops, xax
        mov [xsi].dTabStops, ebx
        shl ebx, 2
        invoke MemClone, [xsi].pTabStops, lParam, ebx
      .endif
    .endif
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListSetTop
; Purpose:    Event procedure for LB_SETTOPINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoList.OnListSetTop,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax < [xcx].Items.dCount
    OCall xcx.SetTopItem, eax
    xor eax, eax
  .else
    mov eax, LB_ERR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnListStorage
; Purpose:    Event procedure for LB_INITSTORAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items that fit. The memory grows with the items.


Method NeoList.OnListStorage,, wParam:WPARAM, lParam:LPARAM
  mov eax, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnMouseHWheel
; Purpose:    Event procedure for WM_MOUSEHWHEEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoList.OnMouseHWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Scale, 48                                   ;Three steps of an arrow
  mov ebx, eax
  mov eax, DWORD ptr wParam
  sar eax, 16
  imul eax, ebx
  add eax, [xsi].sdWheelH
  cdq
  mov ecx, WHEEL_DELTA
  idiv ecx
  mov [xsi].sdWheelH, edx
  add eax, [xsi].sdOffset
  mov ebx, eax
  OCall xsi.SetOffset, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message. Scroll 3 items for each step of the wheel.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoList.OnMouseWheel, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  sar eax, 16
  lea eax, [eax + 2*eax]
  add eax, [xsi].sdWheel
  cdq
  mov ecx, WHEEL_DELTA
  idiv ecx
  mov [xsi].sdWheel, edx
  mov ecx, [xsi].dTopItem
  sub ecx, eax
  mov ebx, ecx
  OCall xsi.SetTopItem, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnSetData
; Purpose:    Event procedure for LB_SETITEMDATA message.
; Arguments:  Arg1: First message parameter, index.
;             Arg2: Second message parameter, value.
; Return:     eax = Zero or LB_ERR.

Method NeoList.OnSetData,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItem, DWORD ptr wParam
  .if xax == NULL
    mov eax, LB_ERR
  .else
    m2m [xax].NEO_ITEM.xData, lParam, xcx
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoList.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  .if [xsi].dCurSel == NEO_NOITEM && [xsi].Items.dCount != 0
    OCall xsi.IsMultiSel
    .if eax != FALSE
      m2z [xsi].dCurSel                                 ;The user sees where the focus is
    .endif
  .endif
  .ifBitSet [xsi].dStyle, LBS_NOTIFY
    OCall xsi.SendCommand, LBN_SETFOCUS                 ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.OnVScroll
; Purpose:    Event procedure for WM_VSCROLL message. It comes from the scrollbar.
; Arguments:  Arg1: First message parameter, LOWORD = SB_xxx.
;             Arg2: Second message parameter, window HANDLE of the scrollbar.
; Return:     eax = Zero.

Method NeoList.OnVScroll, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ScrInfo:SCROLLINFO

  SetObject xsi
  mov ebx, [xsi].dTopItem
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == SB_LINEUP
    dec ebx
  .elseif eax == SB_LINEDOWN
    inc ebx
  .elseif eax == SB_PAGEUP
    OCall xsi.GetPageSize
    sub ebx, eax
  .elseif eax == SB_PAGEDOWN
    OCall xsi.GetPageSize
    add ebx, eax
  .elseif eax == SB_THUMBTRACK || eax == SB_THUMBPOSITION
    mov ScrInfo.cbSize, sizeof(SCROLLINFO)
    mov ScrInfo.fMask, SIF_TRACKPOS
    invoke GetScrollInfo, [xsi].ScrollBar.hWnd, SB_CTL, addr ScrInfo
    mov ebx, ScrInfo.nTrackPos
  .endif
  OCall xsi.SetTopItem, ebx
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.Paint
; Purpose:    Paint the frame and the visible items.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoList.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, hPrevFont:HFONT

  SetObject xsi
  OCall xsi.GetItemHeight
  .if eax != [xsi].dItemHeight                          ;Other font, DPI or touch mode
    invoke PostMessage, [xsi].hWnd, WM_NEO_LAYOUT, 0, 0
  .endif

  mov xbx, pRect
  mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
  mov dPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.PaintFocus, xbx
  CloneRect Rct, RECT ptr [xbx], xax
  mov ebx, $32($OCall(xsi.Scale, -NEO_LIST_RING))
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
  OCall xsi.GetColor, NTC_FACE
  mov ebx, dRadius
  sub ebx, dPixel
  OCall xsi.FillBox, addr Rct, ebx, eax
  OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN

  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  mov ebx, [xsi].dTopItem
  .while TRUE
    OCall xsi.GetItemRect, ebx, addr Rct
    .break .if eax == FALSE
    OCall xsi.PaintItem, ebx, addr Rct
    inc ebx
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PaintImage
; Purpose:    Paint an image before the text of an item. Descendants can redefine it.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, area of the text.
; Return:     eax = Width that is used by the image.

Method NeoList.PaintImage,, dIndex:DWORD, pRect:PRECT
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PaintItem
; Purpose:    Paint an item. The font is already selected in the Canvas.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, visible area of the item.
; Return:     Nothing.

Method NeoList.PaintItem, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local Rct:RECT, dClrText:DWORD, dSelected:DWORD, dBack:DWORD, dRadius:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  mov edi, NTC_FACE
  mov dClrText, NTC_TEXT
  mov eax, dIndex
  mov ecx, eax
  inc ecx                                               ;Part
  mov dSelected, $32($OCall(xsi.IsSelected, eax))
  mov ecx, dIndex
  inc ecx
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
    .if dSelected != FALSE
      mov edi, NTC_SELECTION
    .endif
  .elseif dSelected != FALSE
    mov edi, NTC_ACCENT
    mov dClrText, NTC_ACCENT_TEXT
    .if ecx == [xsi].dHotPart
      mov edi, NTC_ACCENT_HOT
    .endif
  .elseif ecx == [xsi].dHotPart && [xsi].dPanning == FALSE
    mov edi, NTC_FACE_HOT
    mov dClrText, NTC_TEXT_HOT
  .endif
  ;The item with the focus has a frame if several can be selected
  mov dBack, edi
  OCall xsi.IsMultiSel
  mov ecx, dIndex
  mov edx, [xsi].dCtlState
  and edx, NEOS_FOCUSED or NEOS_HIDEFOCUS
  .if eax != FALSE && ecx == [xsi].dCurSel && edx == NEOS_FOCUSED
    OCall xsi.GetColor, NTC_FACE
    OCall xsi.PaintFocusBox, addr Rct, edi, eax
    .if eax != FALSE
      mov edi, NTC_FACE                                 ;It is painted
      jmp @@PaintText
    .endif
    mov ebx, $32($OCall(xsi.Scale, -1))
    GrowRect Rct, ebx
    mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
    OCall xsi.GetFocusColor
    OCall xsi.FillBox, addr Rct, dRadius, eax
    GrowRect Rct, ebx
    OCall xsi.GetColor, NTC_FACE
    OCall xsi.FillBox, addr Rct, dRadius, eax
    mov edi, dBack
  .endif
  .if edi != NTC_FACE
    OCall xsi.GetColor, edi
    mov edi, eax
    mov ebx, $32($OCall(xsi.Scale, -1))
    GrowRect Rct, ebx
    OCall xsi.Scale, NEO_RADIUS - 1
    mov ebx, eax
    OCall xsi.FillBox, addr Rct, ebx, edi
  .endif

@@PaintText:
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.Scale, NEO_LIST_PADDING
  add Rct.left, eax
  sub Rct.right, eax
  mov eax, Rct.top
  add eax, [xsi].dItemHeight                            ;The last item can be cut
  mov Rct.bottom, eax
  .if [xsi].dHorzHeight != 0                             ;The text can be wider than the list
    mov eax, [xsi].sdOffset
    sub Rct.left, eax
    mov eax, Rct.left
    add eax, [xsi].dExtent
    sMax eax, Rct.right, eax
    mov Rct.right, eax
  .endif
  OCall xsi.GetColor, dClrText
  invoke SetTextColor, [xsi].Canvas.hDC, eax
  invoke SaveDC, [xsi].Canvas.hDC
  mov xbx, pRect
  invoke IntersectClipRect, [xsi].Canvas.hDC, [xbx].RECT.left, [xbx].RECT.top, \
                            [xbx].RECT.right, [xbx].RECT.bottom
  OCall xsi.PaintImage, dIndex, addr Rct
  add Rct.left, eax
  OCall xsi.GetItem, dIndex
  add xax, sizeof(NEO_ITEM)
  mov xdi, xax
  OCall xsi.PaintItemText, xdi, addr Rct
  invoke RestoreDC, [xsi].Canvas.hDC, -1
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PaintItemText
; Purpose:    Paint the text of an item. Font and color are selected.
; Arguments:  Arg1: -> Text.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoList.PaintItemText, uses xbx xdi xsi, pString:PSTRING, pRect:PRECT
  local TextSize:POINT, dLength:DWORD, sdStops[NEO_LIST_TABS]:SDWORD, dStops:DWORD, sdY:SDWORD

  SetObject xsi
  mov xdi, pRect
  .ifBitSet [xsi].dStyle, LBS_USETABSTOPS
    ;Tab stops are a quarter of the average character width, like in Windows
    mov dLength, $32($invoke(StrLength, pString))
    invoke GetTextExtentPoint32, [xsi].Canvas.hDC, offset szNeoListLetters, 52, addr TextSize
    mov eax, [xdi].RECT.top
    add eax, [xdi].RECT.bottom
    sub eax, TextSize.y
    sar eax, 1
    mov sdY, eax
    mov dStops, 1
    mov eax, TextSize.x
    shl eax, 3                                          ;32 units
    xor edx, edx
    mov ecx, 52
    div ecx
    mov sdStops[0], eax
    .if [xsi].dTabStops != 0
      m2m dStops, [xsi].dTabStops, eax
      xor ebx, ebx
      .while ebx < dStops
        mov xax, [xsi].pTabStops
        invoke MulDiv, SDWORD ptr [xax + 4*xbx], TextSize.x, 4*52
        mov sdStops[4*xbx], eax
        inc ebx
      .endw
    .endif
    invoke TabbedTextOut, [xsi].Canvas.hDC, [xdi].RECT.left, sdY, pString, dLength, dStops, \
                          addr sdStops, [xdi].RECT.left
  .else
    invoke DrawText, [xsi].Canvas.hDC, pString, -1, xdi, \
                     DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PartAt
; Purpose:    Return the part at a position. The area below the last item is the part after the last one.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Index + 1, or NEO_PART_NONE outside of the list.

Method NeoList.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  OCall xsi.GetListRect, addr Rct
  mov eax, sdX
  mov ecx, sdY
  .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && \
      SDWORD ptr ecx >= Rct.top && SDWORD ptr ecx < Rct.bottom && [xsi].dItemHeight != 0
    mov eax, sdY
    sub eax, Rct.top
    xor edx, edx
    div [xsi].dItemHeight
    add eax, [xsi].dTopItem
    uMin eax, [xsi].Items.dCount, eax
    inc eax
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PartDrag
; Purpose:    The mouse selects the item below it, a finger scrolls.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoList.PartDrag, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  .if [xsi].dItemHeight != 0
    OCall xsi.IsTouchInput
    .if eax != FALSE
      mov ebx, sdY
      sub ebx, [xsi].sdDragY                            ;Way of the finger
      .if [xsi].dPanning == FALSE
        mov edi, $32($OCall(xsi.Scale, NEO_LIST_PAN))
        mov eax, ebx
        cdq
        xor eax, edx
        sub eax, edx                                    ;eax = |ebx|
        .if eax >= edi
          mov [xsi].dPanning, TRUE
        .endif
      .endif
      .if [xsi].dPanning != FALSE
        mov eax, ebx
        cdq
        idiv [xsi].dItemHeight
        mov ebx, [xsi].dDragTop
        sub ebx, eax
        OCall xsi.SetTopItem, ebx
      .endif
    .elseif [xsi].Items.dCount != 0
      OCall xsi.GetListRect, addr Rct
      mov eax, sdY
      .if SDWORD ptr eax < Rct.top                      ;Above or below the list: scroll
        mov ebx, [xsi].dTopItem
        dec ebx
      .elseif SDWORD ptr eax >= Rct.bottom
        OCall xsi.GetPageSize
        mov ebx, [xsi].dTopItem
        add ebx, eax
      .else
        sub eax, Rct.top
        xor edx, edx
        div [xsi].dItemHeight
        mov ebx, [xsi].dTopItem
        add ebx, eax
      .endif
      sMax ebx, 0, ebx
      mov edi, [xsi].Items.dCount
      dec edi
      sMin ebx, edi, ebx
      .if ebx != [xsi].dCurSel
        OCall xsi.IsMultiSel
        .if eax == FALSE
          OCall xsi.Select, ebx
        .elseif [xsi].dStyle & LBS_EXTENDEDSEL
          OCall NULL::NeoList.GetKeys
          or eax, MK_SHIFT
          OCall xsi.UserSelect, ebx, eax
        .endif
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PartPress
; Purpose:    Select the item. A finger selects when it is lifted.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoList.PartPress, uses xbx xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2m [xsi].sdDragY, sdY, eax
  m2m [xsi].dDragTop, [xsi].dTopItem, eax
  mov [xsi].dPanning, FALSE
  OCall xsi.IsTouchInput
  .if eax == FALSE
    mov ebx, dPart
    dec ebx
    OCall xsi.IsMultiSel
    .if eax != FALSE
      OCall NULL::NeoList.GetKeys
      OCall xsi.UserSelect, ebx, eax                    ;Last call, it can destroy the object
    .else
      OCall xsi.Select, ebx                             ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.PartRelease
; Purpose:    Select the item with a finger and find a double click.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method NeoList.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  mov ebx, dPart
  dec ebx
  mov edi, [xsi].dClickItem
  mov [xsi].dClickItem, NEO_NOITEM
  .if [xsi].dPanning == FALSE && dInside != FALSE && ebx < [xsi].Items.dCount
    OCall xsi.IsMultiSel
    .if eax != FALSE
      OCall xsi.IsTouchInput
      .if eax != FALSE                                  ;A tap also selects the item with the focus
        OCall NULL::NeoList.GetKeys
        OCall xsi.UserSelect, ebx, eax                  ;Last call, it can destroy the object
        ExitMethod
      .endif
    .endif
  .endif
  .if [xsi].dPanning != FALSE
    mov [xsi].dPanning, FALSE
  .elseif dInside != FALSE && ebx < [xsi].Items.dCount
    .if ebx != [xsi].dCurSel
      mov [xsi].dClickItem, ebx
      mov [xsi].dLastClick, $32($invoke(GetMessageTime))
      OCall xsi.IsTouchInput
      .if eax != FALSE
        OCall xsi.Select, ebx                           ;Last call, it can destroy the object
      .endif
    .else
      invoke GetMessageTime
      mov ecx, eax
      sub ecx, [xsi].dLastClick
      mov [xsi].dLastClick, eax
      .if edi == ebx
        mov edi, ecx
        invoke GetDoubleClickTime
        .if edi <= eax
          .ifBitSet [xsi].dStyle, LBS_NOTIFY
            OCall xsi.SendCommand, LBN_DBLCLK           ;Last call, it can destroy the object
          .endif
          ExitMethod
        .endif
      .endif
      mov [xsi].dClickItem, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.Select
; Purpose:    The user selects an item. With multiple selection it works like the keyboard without
;             Shift and Ctrl.
; Arguments:  Arg1: Index.
; Return:     Nothing.


Method NeoList.Select, uses xsi, dIndex:DWORD
  SetObject xsi
  .ifBitClr [xsi].dStyle, LBS_NOSEL
    OCall xsi.IsMultiSel
    .if eax != FALSE
      OCall xsi.UserSelect, dIndex, NEO_LIST_MOVE       ;Last call, it can destroy the object
    .else
      m2m [xsi].dAnchor, dIndex, eax
      ACall xsi.Select, dIndex                          ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.SelectRange
; Purpose:    Select or deselect items. Only with multiple selection.
; Arguments:  Arg1: First index.
;             Arg2: Last index, it can be smaller than the first one.
;             Arg3: TRUE = select.
; Return:     eax = TRUE if something has changed.


Method NeoList.SelectRange, uses xbx xdi xsi, dFirst:DWORD, dLast:DWORD, dSelect:DWORD
  local dChanged:DWORD, dState:DWORD

  SetObject xsi
  m2z dChanged
  .if [xsi].Items.dCount != 0
    mov edi, [xsi].Items.dCount
    dec edi
    mov ebx, dFirst
    mov eax, dLast
    uMin eax, edi, eax
    .if ebx > eax && dLast != -1
      xchg ebx, eax
      uMin eax, edi, eax
    .endif
    mov edi, eax
    m2z dState
    .if dSelect != FALSE
      mov dState, NEO_LIST_SELECTED
    .endif
    .while ebx <= edi
      OCall xsi.GetItem, ebx
      mov ecx, [xax].NEO_ITEM.dState
      and ecx, NEO_LIST_SELECTED
      .if ecx != dState
        xor [xax].NEO_ITEM.dState, NEO_LIST_SELECTED
        mov dChanged, TRUE
      .endif
      inc ebx
    .endw
    .if dChanged != FALSE
      OCall xsi.Invalidate
      invoke NotifyWinEvent, EVENT_OBJECT_SELECTIONWITHIN, [xsi].hWnd, OBJID_CLIENT, 0
    .endif
  .endif
  mov eax, dChanged
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.SetCaretItem
; Purpose:    Give an item the focus and scroll it into the view. The selection stays.
; Arguments:  Arg1: Index.
; Return:     Nothing.


Method NeoList.SetCaretItem, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if ebx < [xsi].Items.dCount
    .if ebx != [xsi].dCurSel
      mov [xsi].dCurSel, ebx
      OCall xsi.Invalidate
      mov eax, [xsi].dCtlState
      and eax, NEOS_FOCUSED
      inc ebx                                           ;Part
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, eax
      dec ebx
    .endif
    OCall xsi.ShowItem, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.SetOffset
; Purpose:    Scroll the list horizontally.
; Arguments:  Arg1: Position in pixels. It is limited to the range.
; Return:     Nothing.


Method NeoList.SetOffset, uses xbx xsi, sdPos:SDWORD
  local Rct:RECT

  SetObject xsi
  xor ebx, ebx
  .if [xsi].dHorzHeight != 0
    OCall xsi.GetListRect, addr Rct
    mov ebx, [xsi].dExtent
    sub ebx, Rct.right
    add ebx, Rct.left
    sMin ebx, sdPos, ebx
    sMax ebx, 0, ebx
  .endif
  .if ebx != [xsi].sdOffset
    mov [xsi].sdOffset, ebx
    OCall xsi.Invalidate
  .endif
  .if [xsi].dHorzHeight != 0
    OCall [xsi].HorzBar::NeoScrollBar.SetPos, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.SetTopItem
; Purpose:    Scroll the list.
; Arguments:  Arg1: Index of the first visible item. It is limited to the range.
; Return:     Nothing.

Method NeoList.SetTopItem, uses xbx xsi, sdIndex:SDWORD
  SetObject xsi
  mov ebx, [xsi].Items.dCount
  OCall xsi.GetPageSize
  sub ebx, eax
  sMin ebx, sdIndex, ebx
  sMax ebx, 0, ebx
  .if ebx != [xsi].dTopItem
    mov [xsi].dTopItem, ebx
    OCall xsi.Invalidate
  .endif
  .if [xsi].dBarWidth != 0
    OCall [xsi].ScrollBar::NeoScrollBar.SetPos, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.ShowItem
; Purpose:    Scroll an item into the view.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoList.ShowItem, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov ebx, dIndex
  .if ebx < [xsi].dTopItem
    OCall xsi.SetTopItem, ebx
  .else
    OCall xsi.GetPageSize
    mov ecx, [xsi].dTopItem
    add ecx, eax
    .if ebx >= ecx
      sub ebx, eax
      inc ebx
      OCall xsi.SetTopItem, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoList.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoListClass, $MethodAddr(NeoList.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.UserSelect
; Purpose:    The user clicks on an item or moves to it. Only with multiple selection. The parent
;             is notified if the selection changes.
; Arguments:  Arg1: Index.
;             Arg2: MK_SHIFT, MK_CONTROL and NEO_LIST_MOVE.
; Return:     Nothing.


Method NeoList.UserSelect, uses xbx xdi xsi, dIndex:DWORD, dMode:DWORD
  SetObject xsi
  mov ebx, dIndex
  xor edi, edi                                          ;TRUE = the selection has changed
  .if ebx < [xsi].Items.dCount
    .ifBitSet [xsi].dStyle, LBS_EXTENDEDSEL
      .if dMode & MK_SHIFT                              ;Range
        mov eax, [xsi].dAnchor
        .if eax >= [xsi].Items.dCount
          mov [xsi].dAnchor, ebx
        .endif
        .if !(dMode & MK_CONTROL)
          ;Only the items outside of the range
          uMin [xsi].dAnchor, ebx, eax
          .if eax != 0
            dec eax
            OCall xsi.SelectRange, 0, eax, FALSE
            or edi, eax
          .endif
          uMax [xsi].dAnchor, ebx, eax
          inc eax
          .if eax < [xsi].Items.dCount
            OCall xsi.SelectRange, eax, -1, FALSE
            or edi, eax
          .endif
        .endif
        OCall xsi.SelectRange, [xsi].dAnchor, ebx, TRUE
        or edi, eax
      .else
        .if dMode & MK_CONTROL
          .if !(dMode & NEO_LIST_MOVE)
            OCall xsi.IsSelected, ebx
            xor eax, 1
            OCall xsi.SelectRange, ebx, ebx, eax
            or edi, eax
            mov [xsi].dAnchor, ebx
          .endif
        .else
          .if ebx != 0
            lea eax, [ebx - 1]
            OCall xsi.SelectRange, 0, eax, FALSE
            or edi, eax
          .endif
          lea eax, [ebx + 1]
          .if eax < [xsi].Items.dCount
            OCall xsi.SelectRange, eax, -1, FALSE
            or edi, eax
          .endif
          OCall xsi.SelectRange, ebx, ebx, TRUE
          or edi, eax
          mov [xsi].dAnchor, ebx
        .endif
      .endif
    .elseif !(dMode & NEO_LIST_MOVE)                    ;LBS_MULTIPLESEL
      OCall xsi.IsSelected, ebx
      xor eax, 1
      OCall xsi.SelectRange, ebx, ebx, eax
      or edi, eax
      mov [xsi].dAnchor, ebx
    .endif
    OCall xsi.SetCaretItem, ebx
    .if edi != FALSE
      OCall xsi.NotifyParent                            ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoList.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoList.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoListID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
