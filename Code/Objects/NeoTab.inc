; ==================================================================================================
; Title:      NeoTab.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoTab objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoTabClass, "OAC_NeoTab"
else
  externdef szNeoTabClass:CHR                               ;Defined in the object library
endif

NEO_TAB_IMAGE         equ   0000FFFFh                   ;NEO_ITEM.dExtra: image + 1, 0 = none
NEO_TAB_STATE         equ   16                          ;NEO_ITEM.dExtra: first bit of TCIS_xxx

DEF_NEOTAB            textequ <DEF_NEOCONTROL>


; --------------------------------------------------------------------------------------------------
; Object:     NeoTab
; Purpose:    Implement a row of tabs.
; Notes:      - It works like the tab control of Windows, but it is only the row: give it the height of
;               GetIdealSize and show the pages below it. TCM_ADJUSTRECT returns the area for a page if
;               the control also covers the pages.
;             - Messages: TCM_INSERTITEM, TCM_DELETEITEM, TCM_DELETEALLITEMS, TCM_GETITEMCOUNT,
;               TCM_GETCURSEL, TCM_SETCURSEL, TCM_GETITEMRECT, TCM_ADJUSTRECT, TCM_GETITEM, TCM_SETITEM,
;               TCM_HITTEST, TCM_SETITEMSIZE, TCM_SETPADDING, TCM_SETMINTABWIDTH, TCM_GETROWCOUNT,
;               TCM_GETIMAGELIST, TCM_SETIMAGELIST, TCM_REMOVEIMAGE, TCM_HIGHLIGHTITEM,
;               TCM_GETCURFOCUS, TCM_SETCURFOCUS, TCM_DESELECTALL, TCM_GETTOOLTIPS, TCM_SETTOOLTIPS,
;               TCM_GETEXTENDEDSTYLE, TCM_SETEXTENDEDSTYLE and TCM_GETUNICODEFORMAT.
;             - Of TCITEM the text, the image, the state and lParam are used.
;             - TCM_SETITEMSIZE, TCM_SETPADDING and TCM_SETMINTABWIDTH are in pixels, like in Windows. The
;               application sends them again if the DPI changes. The width of TCM_SETITEMSIZE needs
;               TCS_FIXEDWIDTH.
;             - TCS_TOOLTIPS creates a NeoTooltip. It asks the parent with TTN_GETDISPINFO for the text, the
;               ID is the index of the tab. The program has to load the object NeoTooltip.
;             - TCS_BUTTONS, TCS_VERTICAL, TCS_MULTILINE and the owner draw style don't exist.
;             - The parent gets WM_NOTIFY with TCN_SELCHANGING (TRUE = keep the tab) and
;               TCN_SELCHANGE.
;             - If the tabs don't fit, all get narrower and the texts end with "...".
;             - Keyboard: arrows, Home, End.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoTab", WS_TABSTOP, x, y, w, h

Object NeoTab, NeoTabID, NeoItems
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    GetItemRect,    DWORD, PRECT
  RedefineMethod    InsertItem,     DWORD, PSTRING, XWORD
  RedefineMethod    Layout
  RedefineMethod    NotifyParent
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
  RedefineMethod    Select,         DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     GetRowHeight
  VirtualMethod     PaintLabel,     DWORD, PRECT
  VirtualMethod     UpdateTips

  VirtualEvent      OnGetDlgCode,   WM_GETDLGCODE
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnTabAdjust,    TCM_ADJUSTRECT
  VirtualEvent      OnTabDelete,    TCM_DELETEITEM
  VirtualEvent      OnTabDelImage,  TCM_REMOVEIMAGE
  VirtualEvent      OnTabDeselect,  TCM_DESELECTALL
  VirtualEvent      OnTabGetCount,  TCM_GETITEMCOUNT
  VirtualEvent      OnTabGetExStyle,TCM_GETEXTENDEDSTYLE
  VirtualEvent      OnTabGetImages, TCM_GETIMAGELIST
  VirtualEvent      OnTabGetItem,   TCM_GETITEM
  VirtualEvent      OnTabGetRect,   TCM_GETITEMRECT
  VirtualEvent      OnTabGetRows,   TCM_GETROWCOUNT
  VirtualEvent      OnTabGetSel,    TCM_GETCURSEL, TCM_GETCURFOCUS
  VirtualEvent      OnTabGetTips,   TCM_GETTOOLTIPS
  VirtualEvent      OnTabHighlight, TCM_HIGHLIGHTITEM
  VirtualEvent      OnTabHitTest,   TCM_HITTEST
  VirtualEvent      OnTabInsert,    TCM_INSERTITEM
  VirtualEvent      OnTabReset,     TCM_DELETEALLITEMS
  VirtualEvent      OnTabSetExStyle,TCM_SETEXTENDEDSTYLE
  VirtualEvent      OnTabSetFocus,  TCM_SETCURFOCUS
  VirtualEvent      OnTabSetImages, TCM_SETIMAGELIST
  VirtualEvent      OnTabSetItem,   TCM_SETITEM
  VirtualEvent      OnTabSetMin,    TCM_SETMINTABWIDTH
  VirtualEvent      OnTabSetPadding,TCM_SETPADDING
  VirtualEvent      OnTabSetSel,    TCM_SETCURSEL
  VirtualEvent      OnTabSetSize,   TCM_SETITEMSIZE
  VirtualEvent      OnTabSetTips,   TCM_SETTOOLTIPS

  DefineVariable    dRowHeight,     DWORD,      0       ;Used by the last Layout
  DefineVariable    hImages,        HIMAGELIST, 0       ;TCM_SETIMAGELIST, not destroyed
  DefineVariable    hTips,          HWND,       0       ;Tooltip
  DefineVariable    hOwnTips,       HWND,       0       ;TCS_TOOLTIPS
  DefineVariable    dTipCount,      DWORD,      0       ;Tabs that the tooltip knows
  DefineVariable    dTabWidth,      DWORD,      0       ;TCM_SETITEMSIZE, 0 = calculated
  DefineVariable    dTabHeight,     DWORD,      0
  DefineVariable    sdMinWidth,     SDWORD,     -1      ;TCM_SETMINTABWIDTH, -1 = none
  DefineVariable    sdPaddingX,     SDWORD,     -1      ;TCM_SETPADDING, -1 = calculated
  DefineVariable    sdPaddingY,     SDWORD,     -1
  DefineVariable    dExStyle,       DWORD,      0       ;TCS_EX_xxx, only stored

  RedefineVariable  pClassName,     offset szNeoTabClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_TAB_HEIGHT        equ   38                          ;Metrics at 96 DPI
NEO_TAB_HEIGHT_TOUCH  equ   48
NEO_TAB_PADDING       equ   14                          ;Space beside the text
NEO_TAB_RING          equ   3                           ;Space for the focus ring
NEO_TAB_LINE          equ   3                           ;Line below the selected tab
NEO_TAB_GAP           equ   6                           ;Between image and text

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.GetIdealSize
; Purpose:    Return the size that shows all texts completely.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoTab.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  OCall xsi.Layout
  mov [xbx].POINT.y, $32($OCall(xsi.GetRowHeight))
  m2z [xbx].POINT.x
  .ColForEach [xsi].Items, edi
    mov eax, [xax].NEO_ITEM.sdSize
    add [xbx].POINT.x, eax
  .ColNext
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.GetItemRect
; Purpose:    Return the area of a tab.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the tab is visible.

Method NeoTab.GetItemRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local Rct:RECT, sdTotal:SDWORD

  SetObject xsi
  mov xbx, pRect
  invoke MemZero, xbx, sizeof(RECT)
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov xdi, xax
    invoke GetClientRect, [xsi].hWnd, addr Rct
    ;The last tab gives the width of all
    mov eax, [xsi].Items.dCount
    dec eax
    OCall xsi.GetItem, eax
    mov ecx, [xax].NEO_ITEM.sdPos
    add ecx, [xax].NEO_ITEM.sdSize
    mov sdTotal, ecx
    m2m [xbx].RECT.left, [xdi].NEO_ITEM.sdPos, eax
    add eax, [xdi].NEO_ITEM.sdSize
    mov [xbx].RECT.right, eax
    m2m [xbx].RECT.bottom, [xsi].dRowHeight, eax
    mov eax, sdTotal
    .if SDWORD ptr eax > Rct.right                      ;Not enough room
      invoke MulDiv, [xbx].RECT.left, Rct.right, sdTotal
      mov [xbx].RECT.left, eax
      invoke MulDiv, [xbx].RECT.right, Rct.right, sdTotal
      mov [xbx].RECT.right, eax
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.GetRowHeight
; Purpose:    Return the height of the tabs for the font, the DPI and the touch mode.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoTab.GetRowHeight, uses xbx xsi
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC, sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  .if [xsi].dTabHeight != 0
    mov eax, [xsi].dTabHeight
    ExitMethod
  .endif
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, NEO_TAB_HEIGHT
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NEO_TAB_HEIGHT_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  .if [xsi].hImages != 0
    invoke ImageList_GetIconSize, [xsi].hImages, addr sdWidth, addr sdHeight
    mov eax, sdHeight
    .if SDWORD ptr eax > TM.tmHeight
      mov TM.tmHeight, eax
    .endif
  .endif
  OCall xsi.Scale, 2*(NEO_TAB_RING + NEO_TAB_LINE) + 4
  .if [xsi].sdPaddingY != -1
    mov eax, [xsi].sdPaddingY
    shl eax, 1
  .endif
  add eax, TM.tmHeight
  uMax eax, ebx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.InsertItem
; Purpose:    Insert a tab. The first tab is selected.
; Arguments:  Arg1: Index. A wrong index, e.g. NEO_NOITEM, appends the tab.
;             Arg2: -> Text or NULL.
;             Arg3: Value of the application.
; Return:     eax = Index of the new tab, or NEO_NOITEM.

Method NeoTab.InsertItem, uses xbx xsi, dIndex:DWORD, pText:PSTRING, xData:XWORD
  SetObject xsi
  ACall xsi.InsertItem, dIndex, pText, xData
  mov ebx, eax
  .if [xsi].Items.dCount == 1
    OCall xsi.SetCurSel, 0
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.Layout
; Purpose:    Measure the texts.
; Arguments:  None.
; Return:     Nothing.

Method NeoTab.Layout, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, sdPos:SDWORD, dPadding:DWORD, dIndex:DWORD
  local dLength:DWORD, dImage:DWORD, sdWidth:SDWORD, sdHeight:SDWORD

  SetObject xsi
  mov [xsi].dRowHeight, $32($OCall(xsi.GetRowHeight))
  OCall xsi.Scale, 2*NEO_TAB_PADDING
  .if [xsi].sdPaddingX != -1
    mov eax, [xsi].sdPaddingX
    shl eax, 1
  .endif
  mov dPadding, eax
  m2z dImage                                            ;Width of an image and the gap
  .if [xsi].hImages != 0
    invoke ImageList_GetIconSize, [xsi].hImages, addr sdWidth, addr sdHeight
    OCall xsi.Scale, NEO_TAB_GAP
    add eax, sdWidth
    mov dImage, eax
  .endif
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
    .if [xbx].NEO_ITEM.dExtra & NEO_TAB_IMAGE
      add eax, dImage
    .endif
    .if ([xsi].dStyle & TCS_FIXEDWIDTH) && [xsi].dTabWidth != 0
      mov eax, [xsi].dTabWidth
    .elseif [xsi].sdMinWidth != -1
      sMax eax, [xsi].sdMinWidth, eax
    .endif
    mov [xbx].NEO_ITEM.sdSize, eax
    add sdPos, eax
  .ColNext
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  OCall xsi.UpdateTips
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.NotifyParent
; Purpose:    Tell the parent that the user has selected another tab.
; Arguments:  None.
; Return:     Nothing.

Method NeoTab.NotifyParent
  SetObject xcx
  OCall xcx.SendNotify, NULL, TCN_SELCHANGE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTab.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov [xsi].dHostType, UIA_TabControlTypeId
  mov [xsi].dItemType, UIA_TabItemControlTypeId
  ACall xsi.OnCreate, wParam, lParam
  .ifBitSet [xsi].dStyle, TCS_TOOLTIPS
    invoke CreateWindowEx, WS_EX_TOPMOST, $OfsCStr("OAC_NeoTooltip"), NULL, \
                           WS_POPUP or TTS_ALWAYSTIP or TTS_NOPREFIX, 0, 0, 0, 0, [xsi].hWnd, 0, hInstance, NULL
    mov [xsi].hOwnTips, xax
    mov [xsi].hTips, xax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoTab.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].hTips
  .if [xsi].hOwnTips != 0
    invoke DestroyWindow, [xsi].hOwnTips
    m2z [xsi].hOwnTips
  .endif
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = DLGC_xxx.

Method NeoTab.OnGetDlgCode,, wParam:WPARAM, lParam:LPARAM
  mov eax, DLGC_WANTARROWS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTab.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov edi, [xsi].Items.dCount
  .if edi != 0
    dec edi                                             ;Last tab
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
    .endif
    sMax ebx, 0, ebx
    sMin ebx, edi, ebx
    OCall xsi.Select, ebx                               ;Last call, it can destroy the object
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the parent. It gets the notifications of the tooltip.


Method NeoTab.OnNotify,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  mov xax, [xdx].NMHDR.hwndFrom
  .if xax != 0 && xax == [xcx].hTips
    invoke GetParent, [xcx].hWnd
    invoke SendMessage, xax, WM_NOTIFY, wParam, lParam
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabAdjust
; Purpose:    Event procedure for TCM_ADJUSTRECT message.
; Arguments:  Arg1: First message parameter, TRUE = from the page to the control, FALSE = to the page.
;             Arg2: Second message parameter, -> RECT.
; Return:     eax = Zero.

Method NeoTab.OnTabAdjust,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  mov eax, [xcx].dRowHeight
  .if wParam != FALSE
    sub [xdx].RECT.top, eax
  .else
    add [xdx].RECT.top, eax
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabDelete
; Purpose:    Event procedure for TCM_DELETEITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tab was deleted.

Method NeoTab.OnTabDelete,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.DeleteItem, DWORD ptr wParam
  xor ecx, ecx
  .if eax != NEO_NOITEM
    inc ecx
  .endif
  mov eax, ecx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabDelImage
; Purpose:    Event procedure for TCM_REMOVEIMAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoTab.OnTabDelImage, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dIndex:DWORD

  SetObject xsi
  .if [xsi].hImages != 0
    invoke ImageList_Remove, [xsi].hImages, DWORD ptr wParam
    .if eax != FALSE
      mov ebx, DWORD ptr wParam
      inc ebx                                           ;As stored in dExtra
      .ColForEach [xsi].Items, dIndex
        mov ecx, [xax].NEO_ITEM.dExtra
        and ecx, NEO_TAB_IMAGE
        .if ecx == ebx
          and [xax].NEO_ITEM.dExtra, not NEO_TAB_IMAGE  ;This tab has no image now
        .elseif ecx > ebx
          dec [xax].NEO_ITEM.dExtra
        .endif
      .ColNext
      OCall xsi.ItemsChanged
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabDeselect
; Purpose:    Event procedure for TCM_DESELECTALL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. It is only for TCS_BUTTONS, tabs always have a selection.


Method NeoTab.OnTabDeselect,, wParam:WPARAM, lParam:LPARAM
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetCount
; Purpose:    Event procedure for TCM_GETITEMCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of tabs.

Method NeoTab.OnTabGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Items.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetExStyle
; Purpose:    Event procedure for TCM_GETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TCS_EX_xxx.


Method NeoTab.OnTabGetExStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dExStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetImages
; Purpose:    Event procedure for TCM_GETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HIMAGELIST or 0.


Method NeoTab.OnTabGetImages,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetItem
; Purpose:    Event procedure for TCM_GETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoTab.OnTabGetItem, uses xbx xdi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD, dSelected:DWORD

  SetObject xcx
  m2m dSelected, [xcx].dCurSel, eax
  OCall xcx.GetItem, DWORD ptr wParam
  .if xax != NULL
    mov xdi, xax
    mov xbx, lParam
    .ifBitSet [xbx].TCITEM.mask_, TCIF_PARAM
      m2m [xbx].TCITEM.lParam, [xdi].NEO_ITEM.xData, xax
    .endif
    .ifBitSet [xbx].TCITEM.mask_, TCIF_IMAGE
      mov eax, [xdi].NEO_ITEM.dExtra
      and eax, NEO_TAB_IMAGE
      dec eax
      mov [xbx].TCITEM.iImage, eax
    .endif
    .ifBitSet [xbx].TCITEM.mask_, TCIF_STATE
      mov eax, [xdi].NEO_ITEM.dExtra
      shr eax, NEO_TAB_STATE
      mov ecx, DWORD ptr wParam
      .if ecx == dSelected
        or eax, TCIS_BUTTONPRESSED                      ;Like in Windows
      .endif
      and eax, [xbx].TCITEM.dwStateMask
      mov [xbx].TCITEM.dwState, eax
    .endif
    .if ([xbx].TCITEM.mask_ & TCIF_TEXT) && [xbx].TCITEM.pszText != NULL && [xbx].TCITEM.cchTextMax > 0
      mov eax, [xbx].TCITEM.cchTextMax
      dec eax
      mov dLength, eax
      add xdi, sizeof(NEO_ITEM)
      invoke StrCCopy, [xbx].TCITEM.pszText, xdi, dLength
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetRect
; Purpose:    Event procedure for TCM_GETITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the index is valid.

Method NeoTab.OnTabGetRect,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItemRect, DWORD ptr wParam, PRECT ptr lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetRows
; Purpose:    Event procedure for TCM_GETROWCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 1, all tabs are in one row. 0 without tabs.


Method NeoTab.OnTabGetRows,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].Items.dCount != 0
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetSel
; Purpose:    Event procedure for TCM_GETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoTab.OnTabGetSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCurSel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabGetTips
; Purpose:    Event procedure for TCM_GETTOOLTIPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HANDLE of the tooltip or 0.


Method NeoTab.OnTabGetTips,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hTips
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabHighlight
; Purpose:    Event procedure for TCM_HIGHLIGHTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoTab.OnTabHighlight, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetItem, DWORD ptr wParam
  .if xax != NULL
    and [xax].NEO_ITEM.dExtra, not (TCIS_HIGHLIGHTED shl NEO_TAB_STATE)
    .if WORD ptr lParam != FALSE
      or [xax].NEO_ITEM.dExtra, TCIS_HIGHLIGHTED shl NEO_TAB_STATE
    .endif
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabHitTest
; Purpose:    Event procedure for TCM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.


Method NeoTab.OnTabHitTest, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Tab:RECT, sdWidth:SDWORD, sdHeight:SDWORD, TextSize:POINT, dLength:DWORD, hDC:HDC, hPrevFont:HFONT
  local dIndex:DWORD

  SetObject xsi
  mov xbx, lParam
  OCall xsi.PartAt, [xbx].TCHITTESTINFO.pt.x, [xbx].TCHITTESTINFO.pt.y
  mov edi, eax
  dec edi
  mov [xbx].TCHITTESTINFO.flags, TCHT_NOWHERE
  .if edi < [xsi].Items.dCount
    mov [xbx].TCHITTESTINFO.flags, TCHT_ONITEMLABEL
    OCall xsi.GetItem, edi
    .if ([xax].NEO_ITEM.dExtra & NEO_TAB_IMAGE) && [xsi].hImages != 0
      ;The image is before the text, both are in the middle of the tab
      add xax, sizeof(NEO_ITEM)
      mov dIndex, edi
      mov xdi, xax
      mov hDC, $invoke(GetDC, [xsi].hWnd)
      OCall xsi.OnGetFont, 0, 0
      mov hPrevFont, $invoke(SelectObject, hDC, xax)
      mov dLength, $32($invoke(StrLength, xdi))
      invoke GetTextExtentPoint32, hDC, xdi, dLength, addr TextSize
      invoke SelectObject, hDC, hPrevFont
      invoke ReleaseDC, [xsi].hWnd, hDC
      mov edi, dIndex
      invoke ImageList_GetIconSize, [xsi].hImages, addr sdWidth, addr sdHeight
      OCall xsi.GetItemRect, edi, addr Tab
      OCall xsi.Scale, NEO_TAB_GAP
      add eax, TextSize.x
      add eax, sdWidth
      mov ecx, Tab.right
      sub ecx, Tab.left
      sub ecx, eax
      sar ecx, 1
      add ecx, Tab.left                                 ;Left side of the image
      mov eax, [xbx].TCHITTESTINFO.pt.x
      .if SDWORD ptr eax >= ecx
        add ecx, sdWidth
        .if SDWORD ptr eax < ecx
          mov [xbx].TCHITTESTINFO.flags, TCHT_ONITEMICON
        .endif
      .endif
    .endif
    mov eax, edi
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabInsert
; Purpose:    Event procedure for TCM_INSERTITEM message.
; Arguments:  Arg1: First message parameter, index.
;             Arg2: Second message parameter, -> TCITEM.
; Return:     eax = Index or -1.

Method NeoTab.OnTabInsert, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Item:TCITEM

  SetObject xsi
  mov xbx, lParam
  xor eax, eax
  .ifBitSet [xbx].TCITEM.mask_, TCIF_TEXT
    mov xax, [xbx].TCITEM.pszText
  .endif
  xor edx, edx
  .ifBitSet [xbx].TCITEM.mask_, TCIF_PARAM
    mov xdx, [xbx].TCITEM.lParam
  .endif
  mov xdi, xdx
  OCall xsi.InsertItem, DWORD ptr wParam, xax, xdi
  .if eax != NEO_NOITEM && ([xbx].TCITEM.mask_ & (TCIF_IMAGE or TCIF_STATE))
    mov edi, eax
    invoke MemClone, addr Item, xbx, sizeof(TCITEM)
    and Item.mask_, TCIF_IMAGE or TCIF_STATE
    OCall xsi.OnTabSetItem, xdi, addr Item
    mov eax, edi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabReset
; Purpose:    Event procedure for TCM_DELETEALLITEMS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoTab.OnTabReset,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ResetItems
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetExStyle
; Purpose:    Event procedure for TCM_SETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous TCS_EX_xxx.


Method NeoTab.OnTabSetExStyle, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov edx, DWORD ptr wParam                             ;Mask, 0 = all
  .if edx == 0
    dec edx
  .endif
  mov eax, [xcx].dExStyle
  mov ebx, eax
  and DWORD ptr lParam, edx
  not edx
  and eax, edx
  or eax, DWORD ptr lParam
  mov [xcx].dExStyle, eax
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetFocus
; Purpose:    Event procedure for TCM_SETCURFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero. The parent is notified, like after a click.


Method NeoTab.OnTabSetFocus,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Select, DWORD ptr wParam                    ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetImages
; Purpose:    Event procedure for TCM_SETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous HIMAGELIST or 0.


Method NeoTab.OnTabSetImages, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hImages
  m2m [xsi].hImages, lParam, xax
  OCall xsi.ItemsChanged
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetItem
; Purpose:    Event procedure for TCM_SETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoTab.OnTabSetItem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.GetItem, DWORD ptr wParam
  .if xax != NULL
    .ifBitSet [xbx].TCITEM.mask_, TCIF_PARAM
      m2m [xax].NEO_ITEM.xData, [xbx].TCITEM.lParam, xcx
    .endif
    .ifBitSet [xbx].TCITEM.mask_, TCIF_IMAGE
      mov ecx, [xbx].TCITEM.iImage
      inc ecx
      and ecx, NEO_TAB_IMAGE
      and [xax].NEO_ITEM.dExtra, not NEO_TAB_IMAGE
      or [xax].NEO_ITEM.dExtra, ecx
    .endif
    .ifBitSet [xbx].TCITEM.mask_, TCIF_STATE
      mov edx, [xbx].TCITEM.dwStateMask
      mov ecx, [xbx].TCITEM.dwState
      and ecx, edx
      shl ecx, NEO_TAB_STATE
      shl edx, NEO_TAB_STATE
      not edx
      and [xax].NEO_ITEM.dExtra, edx
      or [xax].NEO_ITEM.dExtra, ecx
    .endif
    .ifBitSet [xbx].TCITEM.mask_, TCIF_TEXT
      OCall xsi.SetItemText, DWORD ptr wParam, [xbx].TCITEM.pszText
    .elseif [xbx].TCITEM.mask_ & (TCIF_IMAGE or TCIF_STATE)
      OCall xsi.ItemsChanged
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetMin
; Purpose:    Event procedure for TCM_SETMINTABWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous smallest width.


Method NeoTab.OnTabSetMin, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].sdMinWidth
  m2m [xsi].sdMinWidth, DWORD ptr lParam, eax
  OCall xsi.ItemsChanged
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetPadding
; Purpose:    Event procedure for TCM_SETPADDING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoTab.OnTabSetPadding, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, WORD ptr lParam
  mov [xsi].sdPaddingX, eax
  movzx eax, WORD ptr lParam[2]
  mov [xsi].sdPaddingY, eax
  OCall xsi.ItemsChanged
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetSel
; Purpose:    Event procedure for TCM_SETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the previous tab or -1.

Method NeoTab.OnTabSetSel, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov ebx, [xcx].dCurSel
  OCall xcx.SetCurSel, DWORD ptr wParam
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetSize
; Purpose:    Event procedure for TCM_SETITEMSIZE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous width and height.


Method NeoTab.OnTabSetSize, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dRowHeight
  shl ebx, 16
  mov eax, [xsi].dTabWidth
  .if eax == 0 && [xsi].Items.dCount != 0
    OCall xsi.GetItem, 0
    mov eax, [xax].NEO_ITEM.sdSize
  .endif
  mov bx, ax
  movzx eax, WORD ptr lParam
  mov [xsi].dTabWidth, eax
  movzx eax, WORD ptr lParam[2]
  mov [xsi].dTabHeight, eax
  OCall xsi.ItemsChanged
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.OnTabSetTips
; Purpose:    Event procedure for TCM_SETTOOLTIPS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoTab.OnTabSetTips, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].hTips, wParam, xax
  m2z [xsi].dTipCount
  OCall xsi.UpdateTips
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.Paint
; Purpose:    Paint the tabs.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoTab.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, Tab:RECT, hPrevFont:HFONT, dClrText:DWORD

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
  mov eax, NTC_BORDER_DISABLED
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
    mov eax, NTC_EDGE_LIGHT
  .endif
  OCall xsi.GetColor, eax
  OCall xsi.FillBox, addr Rct, 0, eax

  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItemRect, ebx, addr Tab
    mov dClrText, NTC_WINDOWTEXT
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov dClrText, NTC_TEXT_DISABLED
    .endif

    ;Style with edges: a raised card, the selected one is open to the page
    mov xdx, [xsi].pTheme
    .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
      CloneRect Rct, Tab, xax
      .if ebx != [xsi].dCurSel
        mov edi, $32($OCall(xsi.Scale, NEO_TAB_RING))
        add Rct.top, edi
      .endif
      OCall xsi.GetColor, NTC_BUTTON
      OCall xsi.FillBox, addr Rct, 0, eax
      OCall xsi.PaintEdge, addr Rct, NEO_EDGE_RAISED
      mov edi, $32($OCall(xsi.Scale, 1))
      mov eax, Rct.bottom
      sub eax, edi
      .if ebx == [xsi].dCurSel
        sub eax, edi
        shl edi, 1
        add Rct.left, edi
        sub Rct.right, edi
      .endif
      mov Rct.top, eax
      mov eax, NTC_EDGE_LIGHT
      .if ebx == [xsi].dCurSel
        mov eax, NTC_BUTTON
      .endif
      OCall xsi.GetColor, eax
      OCall xsi.FillBox, addr Rct, 0, eax
    .endif

    ;Room for the lines below, then focus ring or hot face
    CloneRect Rct, Tab, xax
    mov edi, $32($OCall(xsi.Scale, NEO_TAB_LINE + 1))
    sub Rct.bottom, edi
    .if ebx == [xsi].dCurSel
      OCall xsi.PaintFocus, addr Rct
    .endif
    OCall xsi.GetItem, ebx
    mov eax, [xax].NEO_ITEM.dExtra
    .if eax & (TCIS_HIGHLIGHTED shl NEO_TAB_STATE)
      mov edi, $32($OCall(xsi.Scale, -NEO_TAB_RING))
      GrowRect Rct, edi
      mov dClrText, NTC_ACCENT_TEXT
      mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
      OCall xsi.GetColor, NTC_ACCENT
      OCall xsi.FillBox, addr Rct, edi, eax
      mov edi, $32($OCall(xsi.Scale, NEO_TAB_RING))
      GrowRect Rct, edi
      .ifBitSet [xsi].dCtlState, NEOS_DISABLED
        mov dClrText, NTC_TEXT_DISABLED
      .endif
    .endif
    lea eax, [ebx + 1]
    .if eax == [xsi].dHotPart && ebx != [xsi].dCurSel && !([xsi].dCtlState & NEOS_DISABLED) && \
        dClrText != NTC_ACCENT_TEXT
      mov edi, $32($OCall(xsi.Scale, -NEO_TAB_RING))
      GrowRect Rct, edi
      mov dClrText, NTC_TEXT_HOT
      mov edi, $32($OCall(xsi.Scale, NEO_RADIUS))
      OCall xsi.GetColor, NTC_FACE_HOT
      OCall xsi.FillBox, addr Rct, edi, eax
    .endif

    ;Accent line
    mov xdx, [xsi].pTheme
    .if ebx == [xsi].dCurSel && !([xdx].$Obj(NeoTheme).dState & NTS_EDGES)
      CloneRect Rct, Tab, xax
      mov edi, $32($OCall(xsi.Scale, NEO_TAB_RING))
      add Rct.left, edi
      sub Rct.right, edi
      OCall xsi.Scale, NEO_TAB_LINE
      mov ecx, Rct.bottom
      sub ecx, eax
      mov Rct.top, ecx
      mov eax, NTC_ACCENT
      .ifBitSet [xsi].dCtlState, NEOS_DISABLED
        mov eax, NTC_BORDER_DISABLED
      .endif
      OCall xsi.GetColor, eax
      OCall xsi.FillBox, addr Rct, 1, eax
    .endif

    ;Text
    OCall xsi.GetColor, dClrText
    invoke SetTextColor, [xsi].Canvas.hDC, eax
    CloneRect Rct, Tab, xax
    mov edi, $32($OCall(xsi.Scale, NEO_TAB_RING + 2))
    add Rct.left, edi
    sub Rct.right, edi
    OCall xsi.Scale, NEO_TAB_LINE + 1
    sub Rct.bottom, eax
    OCall xsi.PaintLabel, ebx, addr Rct
    inc ebx
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.PaintLabel
; Purpose:    Paint image and text of a tab in the middle of an area. Font and color are selected.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT.
; Return:     Nothing.


Method NeoTab.PaintLabel, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local Rct:RECT, sdWidth:SDWORD, sdHeight:SDWORD, sdGap:SDWORD, dFlags:DWORD, dLength:DWORD, TextSize:POINT
  local sdImage:SDWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.GetItem, dIndex
  mov xdi, xax
  mov dFlags, DT_SINGLELINE or DT_CENTER or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  mov eax, [xdi].NEO_ITEM.dExtra
  and eax, NEO_TAB_IMAGE
  .if eax != 0 && [xsi].hImages != 0
    dec eax
    mov sdImage, eax
    mov sdGap, $32($OCall(xsi.Scale, NEO_TAB_GAP))
    invoke ImageList_GetIconSize, [xsi].hImages, addr sdWidth, addr sdHeight
    mov dLength, $32($invoke(StrLength, addr [xdi + sizeof(NEO_ITEM)]))
    invoke GetTextExtentPoint32, [xsi].Canvas.hDC, addr [xdi + sizeof(NEO_ITEM)], dLength, addr TextSize
    mov eax, Rct.right
    sub eax, Rct.left
    sub eax, TextSize.x
    sub eax, sdGap
    sub eax, sdWidth
    sar eax, 1
    .if SDWORD ptr eax > 0
      add Rct.left, eax
    .endif
    mov eax, Rct.bottom
    add eax, Rct.top
    sub eax, sdHeight
    sar eax, 1
    mov ebx, eax
    mov ecx, ILD_TRANSPARENT
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov ecx, ILD_TRANSPARENT or ILD_BLEND50
    .endif
    mov dLength, ecx
    invoke GdiFlush
    invoke ImageList_Draw, [xsi].hImages, sdImage, [xsi].Canvas.hDC, Rct.left, ebx, dLength
    mov eax, sdWidth
    add eax, sdGap
    add Rct.left, eax
    mov dFlags, DT_SINGLELINE or DT_LEFT or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
  .endif
  mov eax, Rct.left
  .if SDWORD ptr eax < Rct.right
    invoke DrawText, [xsi].Canvas.hDC, addr [xdi + sizeof(NEO_ITEM)], -1, addr Rct, dFlags
  .endif
  invoke GdiFlush
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Index + 1 or NEO_PART_NONE.

Method NeoTab.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Tab:RECT

  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItemRect, ebx, addr Tab
    inc ebx
    mov eax, sdX
    mov ecx, sdY
    .if SDWORD ptr eax >= Tab.left && SDWORD ptr eax < Tab.right && \
        SDWORD ptr ecx >= Tab.top && SDWORD ptr ecx < Tab.bottom
      mov eax, ebx
      ExitMethod
    .endif
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.PartPress
; Purpose:    Select the tab.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoTab.PartPress,, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xcx
  mov eax, dPart
  dec eax
  OCall xcx.Select, eax                                 ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.PartRelease
; Purpose:    The mouse button was released. The parent gets NM_CLICK, it can give the keyboard to
;             the page.
; Arguments:  Arg1: Part.
;             Arg2: TRUE = the mouse is still on it.
; Return:     Nothing. The object can be destroyed.

Method NeoTab.PartRelease,, dPart:DWORD, dInside:DWORD
  SetObject xcx
  .if dInside != FALSE
    OCall xcx.SendNotify, NULL, NM_CLICK                ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.Select
; Purpose:    The user selects a tab. The parent can refuse it.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoTab.Select, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Items.dCount && eax != [xsi].dCurSel
    OCall xsi.SendNotify, NULL, TCN_SELCHANGING
    .if eax == FALSE
      ACall xsi.Select, dIndex                          ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoTab.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoTabClass, $MethodAddr(NeoTab.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.UpdateTips
; Purpose:    Tell the tooltip where the tabs are.
; Arguments:  None.
; Return:     Nothing.


Method NeoTab.UpdateTips, uses xbx xsi
  local TInfo:TOOLINFO

  SetObject xsi
  .if [xsi].hTips != 0
    invoke MemZero, addr TInfo, sizeof(TOOLINFO)
    mov TInfo.cbSize, sizeof(TOOLINFO)
    mov TInfo.uFlags, TTF_SUBCLASS
    m2m TInfo.hwnd, [xsi].hWnd, xax
    mov xax, LPSTR_TEXTCALLBACK
    mov TInfo.lpszText, xax
    xor ebx, ebx
    .while ebx < [xsi].dTipCount || ebx < [xsi].Items.dCount
      mov eax, ebx
      mov TInfo.uId, xax
      .if ebx >= [xsi].Items.dCount
        invoke SendMessage, [xsi].hTips, TTM_DELTOOL, 0, addr TInfo
      .else
        OCall xsi.GetItemRect, ebx, addr TInfo.rect
        .if ebx < [xsi].dTipCount
          invoke SendMessage, [xsi].hTips, TTM_NEWTOOLRECT, 0, addr TInfo
        .else
          invoke SendMessage, [xsi].hTips, TTM_ADDTOOL, 0, addr TInfo
        .endif
      .endif
      inc ebx
    .endw
    m2m [xsi].dTipCount, [xsi].Items.dCount, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTab.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoTab.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoTabID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
