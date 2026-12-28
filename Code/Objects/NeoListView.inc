; ==================================================================================================
; Title:      NeoListView.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoListView objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoListViewClass, "OAC_NeoListView"
else
  externdef szNeoListViewClass:CHR                          ;Defined in the object library
endif

DEF_NEOLISTVIEW       textequ <DEF_NEOCONTROL>

NEO_LIST_CELL struct                                    ;Text and image of a column
  pText       PSTRING   ?                               ;NULL or LPSTR_TEXTCALLBACK are possible
  sdImage     SDWORD    ?
  if TARGET_BITNESS eq 64
    dUnused   DWORD     ?                               ;The size is a power of 2
  endif
NEO_LIST_CELL ends
PNEO_LIST_CELL typedef ptr NEO_LIST_CELL

NEO_LIST_ROW struct
  lParam      LPARAM    ?                               ;Value of the application
  dState      DWORD     ?                               ;LVIS_xxx without LVIS_FOCUSED
  sdIndent    SDWORD    ?
  dIndex      DWORD     ?                               ;Index before sorting
  dCells      DWORD     ?                               ;Number of cells
  pCells      POINTER   ?                               ;-> NEO_LIST_CELL array
NEO_LIST_ROW ends
PNEO_LIST_ROW typedef ptr NEO_LIST_ROW

NEO_LIST_BOXES struct                                   ;Areas of an item, client coordinates
  Bounds      RECT      {}                              ;Row or cell, it can be outside of the view
  Check       RECT      {}                              ;Empty if there is no check box
  Icon        RECT      {}                              ;Empty if there is no image list
  Label_      RECT      {}
  Select      RECT      {}                              ;Selected area
NEO_LIST_BOXES ends
PNEO_LIST_BOXES typedef ptr NEO_LIST_BOXES

; --------------------------------------------------------------------------------------------------
; Object:     NeoListView
; Purpose:    Implement a list with columns, icons or small icons.
; Notes:      - Messages, notifications and styles like the list view of Windows, SysListView32: LVM_xxx, LVN_xxx,
;               LVITEM, LVCOLUMN. Texts in the string type of the program only.
;             - Views: details with header, list, small icons, icons. Not supported: tiles, groups, free positions
;               of the icons, background images, work areas, tooltips of the items.
;             - LVS_OWNERDATA: the parent has the data, LVN_GETDISPINFO asks for the visible items.
;             - LVS_EX_CHECKBOXES, GRIDLINES, FULLROWSELECT, HEADERDRAGDROP, SUBITEMIMAGES, ONECLICKACTIVATE.
;             - NM_CUSTOMDRAW: colors and own painting of items and cells.
;             - Without the focus the selected items stay visible in gray, with and without LVS_SHOWSELALWAYS.
;             - LVS_EDITLABELS needs NeoEdit in the program.
;             - The image lists are destroyed with the control if LVS_SHAREIMAGELISTS is missing.
;             - Part n of the control is item n - 1.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoListView", LVS_REPORT | WS_TABSTOP, x, y, w, h

Object NeoListView, NeoListViewID, NeoScrollView
  VirtualMethod     GetItem,          DWORD
  VirtualMethod     GetCell,          DWORD, DWORD, DWORD
  VirtualMethod     SetCellText,      DWORD, DWORD, PSTRING
  VirtualMethod     FreeCells,        PNEO_LIST_ROW, DWORD, DWORD
  VirtualMethod     ShiftCells,       DWORD, SDWORD
  VirtualMethod     GetDisp,          DWORD, DWORD, DWORD, POINTER, PSTRING
  VirtualMethod     GetState,         DWORD
  VirtualMethod     PutState,         DWORD, DWORD
  VirtualMethod     ChangeState,      DWORD, DWORD, DWORD
  VirtualMethod     ClearSelection,   DWORD
  VirtualMethod     SelectAll,        DWORD, DWORD
  VirtualMethod     SelectOnly,       DWORD
  VirtualMethod     SelectRange,      DWORD, DWORD
  VirtualMethod     ClearOutside,     DWORD, DWORD
  VirtualMethod     TellFocus
  VirtualMethod     MoveFocus,        DWORD, DWORD
  VirtualMethod     ToggleCheck,      DWORD
  VirtualMethod     GetCellWidth
  VirtualMethod     MeasureColumn,    DWORD
  VirtualMethod     GetIndentWidth,   DWORD
  VirtualMethod     GetCheckWidth
  VirtualMethod     GetColumns
  RedefineMethod    GetRowCount
  RedefineMethod    GetExtent
  RedefineMethod    GetHeadHeight
  RedefineMethod    GetRowHeight
  VirtualMethod     GetCellRect,      DWORD, PRECT
  VirtualMethod     GetColumnRect,    DWORD, DWORD, PRECT
  VirtualMethod     GetBoxes,         DWORD, PNEO_LIST_BOXES
  VirtualMethod     FindPlace,        SDWORD, SDWORD, POINTER, DWORD
  VirtualMethod     ShowItem,         DWORD
  RedefineMethod    Scrolled
  RedefineMethod    Done
  VirtualMethod     DeleteAll,        DWORD
  VirtualMethod     SendDraw,         POINTER, DWORD, DWORD, DWORD
  VirtualMethod     GetFormat,        DWORD
  VirtualMethod     PaintItem,        DWORD, DWORD
  RedefineMethod    PaintRows
  VirtualMethod     GetBand,          PRECT
  VirtualMethod     MoveBand,         SDWORD, SDWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  VirtualMethod     Activate,         DWORD, DWORD, SDWORD, SDWORD
  RedefineMethod    OnLButtonDown,    WPARAM, LPARAM
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  VirtualMethod     PressItem
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartRelease,      DWORD, DWORD
  VirtualMethod     GetStep,          DWORD
  VirtualMethod     Find,             DWORD, POINTER
  RedefineMethod    SearchText,       PSTRING, DWORD
  VirtualMethod     BeginEdit,        DWORD
  RedefineMethod    EditDone,         PSTRING
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  VirtualMethod     TakeStyle,        DWORD
  RedefineMethod    OnSetFont,        WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,      WPARAM, LPARAM
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  VirtualMethod     SetColumnWidth,   DWORD, SDWORD
  VirtualMethod     FitColumn,        DWORD, DWORD
  VirtualMethod     TakeColumn,       POINTER, POINTER
  StaticMethod      CompareItems,     POINTER, POINTER
  VirtualMethod     Sort,             POINTER, LPARAM, DWORD
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnRButtonDown,  WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,    WM_RBUTTONUP
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnStyleChanged, WM_STYLECHANGED
  VirtualEvent      OnNotify,       WM_NOTIFY
  VirtualEvent      OnGetCount,     LVM_GETITEMCOUNT
  VirtualEvent      OnGetView,      LVM_GETVIEW
  VirtualEvent      OnGetExStyle,   LVM_GETEXTENDEDLISTVIEWSTYLE
  VirtualEvent      OnGetSelCount,  LVM_GETSELECTEDCOUNT
  VirtualEvent      OnGetCallback,  LVM_GETCALLBACKMASK
  VirtualEvent      OnGetMark,      LVM_GETSELECTIONMARK
  VirtualEvent      OnGetHeader,    LVM_GETHEADER
  VirtualEvent      OnGetEdit,      LVM_GETEDITCONTROL
  VirtualEvent      OnGetSelColumn, LVM_GETSELECTEDCOLUMN
  VirtualEvent      OnSetSelColumn, LVM_SETSELECTEDCOLUMN
  VirtualEvent      OnSetMark,      LVM_SETSELECTIONMARK
  VirtualEvent      OnSetCallback,  LVM_SETCALLBACKMASK
  VirtualEvent      OnGetBkColor,   LVM_GETBKCOLOR
  VirtualEvent      OnSetBkColor,   LVM_SETBKCOLOR
  VirtualEvent      OnGetTextColor, LVM_GETTEXTCOLOR
  VirtualEvent      OnSetTextColor, LVM_SETTEXTCOLOR
  VirtualEvent      OnGetTextBk,    LVM_GETTEXTBKCOLOR
  VirtualEvent      OnSetTextBk,    LVM_SETTEXTBKCOLOR
  VirtualEvent      OnGetImageList, LVM_GETIMAGELIST
  VirtualEvent      OnSetImageList, LVM_SETIMAGELIST
  VirtualEvent      OnGetItem,      LVM_GETITEM
  VirtualEvent      OnGetItemText,  LVM_GETITEMTEXT
  VirtualEvent      OnSetItemText,  LVM_SETITEMTEXT
  VirtualEvent      OnSetItem,      LVM_SETITEM
  VirtualEvent      OnInsertItem,   LVM_INSERTITEM
  VirtualEvent      OnDeleteItem,   LVM_DELETEITEM
  VirtualEvent      OnDeleteAll,    LVM_DELETEALLITEMS
  VirtualEvent      OnSetCount,     LVM_SETITEMCOUNT
  VirtualEvent      OnGetState,     LVM_GETITEMSTATE
  VirtualEvent      OnSetState,     LVM_SETITEMSTATE
  VirtualEvent      OnGetNext,      LVM_GETNEXTITEM
  VirtualEvent      OnFindItem,     LVM_FINDITEM
  VirtualEvent      OnGetItemRect,  LVM_GETITEMRECT
  VirtualEvent      OnGetSubRect,   LVM_GETSUBITEMRECT
  VirtualEvent      OnGetPos,       LVM_GETITEMPOSITION
  VirtualEvent      OnGetOrigin,    LVM_GETORIGIN
  VirtualEvent      OnGetViewRect,  LVM_GETVIEWRECT
  VirtualEvent      OnHitTest,      LVM_HITTEST
  VirtualEvent      OnSubHitTest,   LVM_SUBITEMHITTEST
  VirtualEvent      OnEnsure,       LVM_ENSUREVISIBLE
  VirtualEvent      OnIsVisible,    LVM_ISITEMVISIBLE
  VirtualEvent      OnScroll,       LVM_SCROLL
  VirtualEvent      OnRedraw,       LVM_REDRAWITEMS, LVM_UPDATE
  VirtualEvent      OnArrange,      LVM_ARRANGE
  VirtualEvent      OnGetTop,       LVM_GETTOPINDEX
  VirtualEvent      OnGetPage,      LVM_GETCOUNTPERPAGE
  VirtualEvent      OnSetView,      LVM_SETVIEW
  VirtualEvent      OnSetExStyle,   LVM_SETEXTENDEDLISTVIEWSTYLE
  VirtualEvent      OnInsertColumn, LVM_INSERTCOLUMN
  VirtualEvent      OnDeleteColumn, LVM_DELETECOLUMN
  VirtualEvent      OnGetColumn,    LVM_GETCOLUMN
  VirtualEvent      OnSetColumn,    LVM_SETCOLUMN
  VirtualEvent      OnGetColWidth,  LVM_GETCOLUMNWIDTH
  VirtualEvent      OnSetColWidth,  LVM_SETCOLUMNWIDTH
  VirtualEvent      OnGetColOrder,  LVM_GETCOLUMNORDERARRAY
  VirtualEvent      OnSetColOrder,  LVM_SETCOLUMNORDERARRAY
  VirtualEvent      OnSortItems,    LVM_SORTITEMS
  VirtualEvent      OnSortItemsEx,  LVM_SORTITEMSEX
  VirtualEvent      OnEditLabel,    LVM_EDITLABEL
  VirtualEvent      OnCancelEdit,   LVM_CANCELEDITLABEL
  VirtualEvent      OnGetStrWidth,  LVM_GETSTRINGWIDTH
  VirtualEvent      OnSetSpacing,   LVM_SETICONSPACING
  VirtualEvent      OnGetSpacing,   LVM_GETITEMSPACING
  VirtualEvent      OnApproxRect,   LVM_APPROXIMATEVIEWRECT
  VirtualEvent      OnGetHotItem,   LVM_GETHOTITEM
  VirtualEvent      OnGetSearch,    LVM_GETISEARCHSTRING

  Embed             Header,         NeoHeader
  Embed             Items,          DataCollection      ;NEO_LIST_ROW, empty with LVS_OWNERDATA
  DefineVariable    dCount,         DWORD,      0       ;Number of items
  DefineVariable    dView,          DWORD,      LV_VIEW_ICON;LV_VIEW_xxx
  DefineVariable    dExStyle,       DWORD,      0       ;LVS_EX_xxx
  DefineVariable    dCallback,      DWORD,      0       ;State bits that the parent has
  DefineVariable    dFocus,         DWORD,      -1      ;Item with the focus
  DefineVariable    dMark,          DWORD,      -1      ;Start of a range
  DefineVariable    dSelCount,      DWORD,      0       ;Number of selected items
  DefineVariable    dSelColumn,     DWORD,      -1
  DefineVariable    pSelBits,       POINTER,    NULL    ;LVS_OWNERDATA: one bit for each item
  DefineVariable    hImgNormal,     HIMAGELIST, 0
  DefineVariable    hImgSmall,      HIMAGELIST, 0
  DefineVariable    hImgState,      HIMAGELIST, 0
  DefineVariable    NormalSize,     POINT,      {}
  DefineVariable    SmallSize,      POINT,      {}
  DefineVariable    StateSize,      POINT,      {}
  DefineVariable    sdSpaceX,       SDWORD,     0       ;LVM_SETICONSPACING, 0 = standard
  DefineVariable    sdSpaceY,       SDWORD,     0
  DefineVariable    sdUserWidth,    SDWORD,     0       ;Width of the cells, 0 = longest text
  DefineVariable    sdAutoWidth,    SDWORD,     0       ;Measured width, 0 = not known
  DefineVariable    dClrText,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dClrTextBk,     COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dEditItem,      DWORD,      -1
  DefineVariable    dPressItem,     DWORD,      -1      ;Item below the pressed mouse
  DefineVariable    dPressFlags,    DWORD,      0       ;LVHT_xxx
  DefineVariable    dPressMode,     DWORD,      0       ;NLP_xxx
  DefineVariable    dHadFocus,      DWORD,      0       ;Focus before the click
  DefineVariable    dBand,          DWORD,      FALSE   ;The mouse marks an area
  DefineVariable    dBandKeep,      DWORD,      0       ;Keep the selected items
  DefineVariable    sdBandX,        SDWORD,     0       ;Start, position in the content
  DefineVariable    sdBandY,        SDWORD,     0
  DefineVariable    BandEnd,        POINT,      {}      ;Client coordinates
  DefineVariable    pSortProc,      POINTER,    NULL    ;Used by CompareItems
  DefineVariable    xSortParam,     LPARAM,     0
  DefineVariable    dSortIndex,     DWORD,      FALSE

  RedefineVariable  pClassName,     offset szNeoListViewClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NLV_ICON_GAP          equ   3                           ;Space around image and text of an icon
NLV_ICON_SPACE        equ   56                          ;Width of an icon cell without the image
NLV_CELL_MIN          equ   60                          ;Smallest width of a cell
NLV_EDIT_MIN          equ   80                          ;Smallest width of the text control
NLV_MEASURE           equ   1000                        ;Items that are measured for a width
NLV_BAND_MAX          equ   20000                       ;Items for the selection of an area
NLV_TIMER_EDIT        equ   1

;What the pressed mouse does (NeoListView.dPressMode)
NLP_NONE              equ   0
NLP_FREE              equ   1                           ;Pressed beside the items
NLP_LATER             equ   2                           ;Deselect the others when it is released
NLP_EDIT              equ   3                           ;Edit the text if there is no double click
NLP_CHECK             equ   4                           ;Check box
NLP_DRAG              equ   5                           ;LVN_BEGINDRAG was sent

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.Activate
; Purpose:    Send a notification with NMITEMACTIVATE.
; Arguments:  Arg1: NM_xxx or LVN_ITEMACTIVATE.
;             Arg2: Index of the item.
;             Arg3: X position in client coordinates.
;             Arg4: Y position in client coordinates.
; Return:     eax = Result of the parent.

Method NeoListView.Activate, uses xsi, dCode:DWORD, dIndex:DWORD, sdX:SDWORD, sdY:SDWORD
  local Info:NMITEMACTIVATE, Hit:LVHITTESTINFO

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMITEMACTIVATE)
  OCall xsi.FindPlace, sdX, sdY, addr Hit, TRUE
  m2m Info.iItem, dIndex, eax
  m2m Info.iSubItem, Hit.iSubItem, eax
  m2m Info.ptAction.x, sdX, eax
  m2m Info.ptAction.y, sdY, eax
  invoke GetKeyState, VK_MENU
  .if eax & 8000h
    or Info.uKeyFlags, 1                                ;LVKF_ALT
  .endif
  OCall xsi.GetModifiers
  .if eax & NVK_CONTROL
    or Info.uKeyFlags, 2                                ;LVKF_CONTROL
  .endif
  .if eax & NVK_SHIFT
    or Info.uKeyFlags, 4                                ;LVKF_SHIFT
  .endif
  OCall xsi.SendNotify, addr Info, dCode                ;Last call, it can destroy the object
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.BeginEdit
; Purpose:    Let the user change the text of an item.
; Arguments:  Arg1: Index of the item.
; Return:     xax = Window HANDLE of the text control or 0.

Method NeoListView.BeginEdit, uses xbx xsi, dIndex:DWORD
  local Info:NMLVDISPINFO, Boxes:NEO_LIST_BOXES, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov ebx, dIndex
  xor eax, eax
  .if ebx < [xsi].dCount
    OCall xsi.EndEdit, FALSE
    OCall xsi.SelectOnly, ebx
    OCall xsi.ShowItem, ebx
    OCall xsi.GetDisp, ebx, 0, LVIF_TEXT or LVIF_STATE, addr Info.item, addr cText
    OCall xsi.SendNotify, addr Info, LVN_BEGINLABELEDIT
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov [xsi].dEditItem, ebx
    OCall xsi.GetBoxes, ebx, addr Boxes
    .if [xsi].dView != LV_VIEW_ICON                     ;Room for more characters
      OCall xsi.Scale, NLV_EDIT_MIN
      add eax, Boxes.Label_.left
      sMax eax, Boxes.Select.right, eax
      sMin eax, Boxes.Label_.right, eax
      sMin eax, [xsi].View.right, eax
      mov Boxes.Label_.right, eax
      OCall xsi.Scale, NEO_VIEW_PADDING
      sub Boxes.Label_.left, eax
    .endif
    OCall xsi.EditLabel, addr Boxes.Label_, addr cText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.ChangeState
; Purpose:    Change the state of an item. The parent is asked first and gets a notification.
; Arguments:  Arg1: Index of the item.
;             Arg2: LVIS_xxx, new values.
;             Arg3: LVIS_xxx, bits to change.
; Return:     eax = TRUE if succeeded.

Method NeoListView.ChangeState, uses xbx xdi xsi, dIndex:DWORD, dNewState:DWORD, dMask:DWORD
  local Header:NMLISTVIEW

  SetObject xsi
  mov eax, dIndex
  .if eax >= [xsi].dCount
    xor eax, eax
    ExitMethod
  .endif
  mov edi, $32($OCall(xsi.GetState, dIndex))            ;Previous state
  mov ebx, dMask
  not ebx
  and ebx, edi
  mov eax, dNewState
  and eax, dMask
  or ebx, eax                                           ;New state
  .if ebx != edi
    invoke MemZero, addr Header, sizeof(NMLISTVIEW)
    m2m Header.iItem, dIndex, eax
    mov Header.uNewState, ebx
    mov Header.uOldState, edi
    mov Header.uChanged, LVIF_STATE
    OCall xsi.GetItem, dIndex
    .if xax != NULL
      m2m Header.lParam, [xax].NEO_LIST_ROW.lParam, xcx
    .endif
    OCall xsi.SendNotify, addr Header, LVN_ITEMCHANGING
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov eax, ebx
    xor eax, edi
    .if eax & LVIS_SELECTED
      .if ebx & LVIS_SELECTED
        .if [xsi].dStyle & LVS_SINGLESEL
          OCall xsi.ClearSelection, dIndex
        .endif
        inc [xsi].dSelCount
      .else
        dec [xsi].dSelCount
      .endif
    .endif
    OCall xsi.PutState, dIndex, ebx
    mov eax, ebx
    xor eax, edi
    .if eax & LVIS_FOCUSED
      mov edi, -1
      .if ebx & LVIS_FOCUSED
        mov edi, [xsi].dFocus
        m2m [xsi].dFocus, dIndex, eax
      .else
        mov [xsi].dFocus, -1
      .endif
      .if edi < [xsi].dCount                            ;The previous item
        m2m dMask, Header.uOldState, eax
        mov Header.iItem, edi
        OCall xsi.GetState, edi
        mov Header.uNewState, eax
        or eax, LVIS_FOCUSED
        mov Header.uOldState, eax
        m2z Header.lParam
        OCall xsi.GetItem, edi
        .if xax != NULL
          m2m Header.lParam, [xax].NEO_LIST_ROW.lParam, xcx
        .endif
        OCall xsi.SendNotify, addr Header, LVN_ITEMCHANGED
        m2m Header.iItem, dIndex, eax
        mov Header.uNewState, ebx
        m2m Header.uOldState, dMask, eax
        m2z Header.lParam
        OCall xsi.GetItem, dIndex
        .if xax != NULL
          m2m Header.lParam, [xax].NEO_LIST_ROW.lParam, xcx
        .endif
      .endif
    .endif
    OCall xsi.Invalidate
    OCall xsi.SendNotify, addr Header, LVN_ITEMCHANGED
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.ClearOutside
; Purpose:    Deselect the items before and after a range.
; Arguments:  Arg1: Index of the first item of the range.
;             Arg2: Index of the last item of the range.
; Return:     Nothing.

Method NeoListView.ClearOutside, uses xbx xdi xsi, dFirst:DWORD, dLast:DWORD
  SetObject xsi
  mov edi, [xsi].dSelCount
  xor ebx, ebx
  .while ebx < [xsi].dCount && edi != 0
    OCall xsi.GetState, ebx
    .if eax & LVIS_SELECTED
      dec edi
      .if ebx < dFirst || ebx > dLast
        OCall xsi.ChangeState, ebx, 0, LVIS_SELECTED
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.ClearSelection
; Purpose:    Deselect the items.
; Arguments:  Arg1: Index of an item that keeps its state, -1 = none.
; Return:     Nothing.

Method NeoListView.ClearSelection, uses xbx xdi xsi, dExcept:DWORD
  SetObject xsi
  mov edi, [xsi].dSelCount
  xor ebx, ebx
  .while ebx < [xsi].dCount && edi != 0
    OCall xsi.GetState, ebx
    .if eax & LVIS_SELECTED
      dec edi
      .if ebx != dExcept
        OCall xsi.ChangeState, ebx, 0, LVIS_SELECTED
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.CompareItems
; Purpose:    Compare two items for SortItems. pSelf -> first NEO_LIST_ROW.
; Arguments:  Arg1: -> Second NEO_LIST_ROW.
;             Arg2: -> NeoListView.
; Return:     eax < 0, 0 or > 0.

Method NeoListView.CompareItems, uses xbx, pRow:POINTER, pView:POINTER
  local xValue1:LPARAM, xValue2:LPARAM

  mov xbx, pView
  mov xcx, pSelf
  mov xdx, pRow
  m2m xValue1, [xcx].NEO_LIST_ROW.lParam, xax
  m2m xValue2, [xdx].NEO_LIST_ROW.lParam, xax
  .if [xbx].$Obj(NeoListView).dSortIndex != FALSE       ;LVM_SORTITEMSEX
    mov eax, [xcx].NEO_LIST_ROW.dIndex
    mov xValue1, xax
    mov eax, [xdx].NEO_LIST_ROW.dIndex
    mov xValue2, xax
  .endif
  invoke PFNLVCOMPARE ptr [xbx].$Obj(NeoListView).pSortProc, xValue1, xValue2, \
                                                      [xbx].$Obj(NeoListView).xSortParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.DeleteAll
; Purpose:    Delete all items.
; Arguments:  Arg1: TRUE = notify the parent.
; Return:     Nothing.

Method NeoListView.DeleteAll, uses xbx xdi xsi, dNotify:DWORD
  local Header:NMLISTVIEW

  SetObject xsi
  invoke MemZero, addr Header, sizeof(NMLISTVIEW)
  mov Header.iItem, -1
  .if dNotify != FALSE && [xsi].dCount != 0
    OCall xsi.SendNotify, addr Header, LVN_DELETEALLITEMS
    .if eax != FALSE
      mov dNotify, FALSE                                ;The parent does not want the others
    .endif
  .endif
  m2z [xsi].dCount
  m2z [xsi].dSelCount
  mov [xsi].dFocus, -1
  mov [xsi].dMark, -1
  m2z [xsi].sdAutoWidth
  mov ebx, [xsi].Items.dCount
  .while ebx != 0
    dec ebx
    OCall xsi.GetItem, ebx
    mov xdi, xax
    .if dNotify != FALSE
      mov Header.iItem, ebx
      m2m Header.lParam, [xdi].NEO_LIST_ROW.lParam, xax
      OCall xsi.SendNotify, addr Header, LVN_DELETEITEM
    .endif
    OCall xsi.FreeCells, xdi, 0, -1
    .if [xdi].NEO_LIST_ROW.pCells != NULL
      MemFree [xdi].NEO_LIST_ROW.pCells
    .endif
    OCall [xsi].Items::DataCollection.DisposeAt, ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoListView.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov ebx, sdValue
  mov eax, dAction
  .if eax == NAX_NEXTSEL
    .while ebx < [xsi].dCount
      OCall xsi.GetState, ebx
      inc ebx
      .if eax & LVIS_SELECTED
        mov eax, ebx
        ExitMethod
      .endif
    .endw
    xor eax, eax
    ExitMethod
  .endif
  dec ebx
  .if ebx >= [xsi].dCount
    mov eax, NAR_INVALID
    ExitMethod
  .endif
  .if eax == NAX_SELECT
    OCall xsi.MoveFocus, ebx, 0
  .elseif eax == NAX_ADDSEL
    OCall xsi.ChangeState, ebx, LVIS_SELECTED, LVIS_SELECTED
  .elseif eax == NAX_REMOVESEL
    OCall xsi.ChangeState, ebx, 0, LVIS_SELECTED
  .elseif eax == NAX_SHOW
    OCall xsi.ShowItem, ebx
  .elseif eax == NAX_TOGGLE && ([xsi].dExStyle & LVS_EX_CHECKBOXES)
    OCall xsi.GetState, ebx
    and eax, LVIS_STATEIMAGEMASK
    xor eax, 3000h
    mov dAction, eax
    OCall xsi.ChangeState, ebx, dAction, LVIS_STATEIMAGEMASK
  .else
    mov eax, NAR_INVALID
    ExitMethod
  .endif
  mov eax, NAR_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.Done, uses xsi
  SetObject xsi
  OCall xsi.DeleteAll, FALSE
  OCall [xsi].Items::DataCollection.Done
  OCall [xsi].Header::NeoHeader.Done
  .if [xsi].pSelBits != NULL
    MemFree [xsi].pSelBits
    m2z [xsi].pSelBits
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.EditDone
; Purpose:    The text control is closed. The parent decides if the text is taken.
; Arguments:  Arg1: -> New text or NULL.
; Return:     Nothing.

Method NeoListView.EditDone, uses xbx xsi, pText:PSTRING
  local Info:NMLVDISPINFO

  SetObject xsi
  mov ebx, [xsi].dEditItem
  mov [xsi].dEditItem, -1
  .if ebx < [xsi].dCount
    invoke MemZero, addr Info, sizeof(NMLVDISPINFO)
    mov Info.item.iItem, ebx
    mov Info.item.mask_, LVIF_TEXT
    m2m Info.item.pszText, pText, xax
    mov Info.item.cchTextMax, NEO_TEXT_MAX
    OCall xsi.GetItem, ebx
    .if xax != NULL
      m2m Info.item.lParam, [xax].NEO_LIST_ROW.lParam, xcx
    .endif
    OCall xsi.SendNotify, addr Info, LVN_ENDLABELEDIT
    .if eax != FALSE && pText != NULL && !([xsi].dStyle & LVS_OWNERDATA)
      OCall xsi.SetCellText, ebx, 0, pText
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.Find
; Purpose:    Find an item.
; Arguments:  Arg1: Index of the item before the first one to compare, -1 = from the beginning.
;             Arg2: -> LVFINDINFO.
; Return:     eax = Index or -1.

Method NeoListView.Find, uses xbx xdi xsi, dStart:DWORD, pInfo:POINTER
  local Item:LVITEM, cText[NEO_TEXT_MAX]:CHR, dLength:DWORD, Ask:NMLVFINDITEM

  SetObject xsi
  mov xdi, pInfo
  assume xdi:ptr LVFINDINFO
  .if [xsi].dStyle & LVS_OWNERDATA
    mov eax, dStart
    inc eax
    .if eax >= [xsi].dCount
      xor eax, eax
    .endif
    mov Ask.iStart, eax
    invoke MemClone, addr Ask.lvfi, xdi, sizeof(LVFINDINFO)
    OCall xsi.SendNotify, addr Ask, LVN_ODFINDITEM
    ExitMethod
  .endif
  mov eax, -1
  .if [xdi].flags & LVFI_NEARESTXY
    ExitMethod
  .endif
  m2z dLength
  .if [xdi].flags & (LVFI_PARTIAL or LVFI_SUBSTRING)
    mov dLength, $32($invoke(StrLength, [xdi].psz))
  .endif
  mov ebx, dStart
  .while TRUE
    inc ebx
    .if ebx >= [xsi].dCount
      .break .if !([xdi].flags & LVFI_WRAP) || dStart == -1
      .break .if [xsi].dCount == 0
      xor ebx, ebx
    .endif
    .if [xdi].flags & LVFI_PARAM
      OCall xsi.GetItem, ebx
      mov xcx, [xax].NEO_LIST_ROW.lParam
      .if xcx == [xdi].lParam
        mov eax, ebx
        ExitMethod
      .endif
    .else
      OCall xsi.GetDisp, ebx, 0, LVIF_TEXT, addr Item, addr cText
      .if dLength != 0
        invoke StrCIComp, addr cText, [xdi].psz, dLength
      .else
        invoke lstrcmpi, addr cText, [xdi].psz
      .endif
      .if eax == 0
        mov eax, ebx
        ExitMethod
      .endif
    .endif
    .break .if ebx == dStart
    mov eax, dStart
    .if SDWORD ptr eax < 0 || eax >= [xsi].dCount
      mov eax, [xsi].dCount
      dec eax
      .break .if ebx == eax
    .endif
  .endw
  assume xdi:NOTHING
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.FindPlace
; Purpose:    Find the item at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
;             Arg3: -> LVHITTESTINFO, flags, iItem and iSubItem are set.
;             Arg4: TRUE = look at all columns, not only at the first one.
; Return:     eax = Index or -1.

Method NeoListView.FindPlace, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, pInfo:POINTER, dColumns:DWORD
  local Boxes:NEO_LIST_BOXES, Rct:RECT, dSub:DWORD, dHit:DWORD, dRow:DWORD

  SetObject xsi
  OCall xsi.Update
  mov ebx, -1
  m2z dSub
  mov dHit, LVHT_NOWHERE
  mov eax, sdX
  mov ecx, sdY
  .if SDWORD ptr ecx < [xsi].View.top
    mov dHit, LVHT_ABOVE
  .elseif SDWORD ptr ecx >= [xsi].View.bottom
    mov dHit, LVHT_BELOW
  .elseif SDWORD ptr eax < [xsi].View.left
    mov dHit, LVHT_TOLEFT
  .elseif SDWORD ptr eax >= [xsi].View.right
    mov dHit, LVHT_TORIGHT
  .elseif [xsi].dRowHeight != 0
    mov eax, sdY
    sub eax, [xsi].View.top
    xor edx, edx
    div [xsi].dRowHeight
    mov ebx, eax                                        ;Row
    .if [xsi].dView == LV_VIEW_LIST
      mov dRow, ebx
      mov edi, $32($OCall(xsi.GetCellWidth))
      mov eax, sdX
      sub eax, [xsi].View.left
      add eax, [xsi].sdLeft
      xor edx, edx
      div edi
      mov ebx, eax                                      ;Column
      OCall xsi.GetPageRows
      .if eax > dRow
        imul ebx, eax
        add ebx, dRow
      .else
        mov ebx, -1
      .endif
    .elseif [xsi].dView == LV_VIEW_DETAILS
      add ebx, [xsi].dTopRow
    .else
      add ebx, [xsi].dTopRow
      mov edi, $32($OCall(xsi.GetColumns))
      imul ebx, edi
      mov dRow, $32($OCall(xsi.GetCellWidth))
      mov eax, sdX
      sub eax, [xsi].View.left
      xor edx, edx
      div dRow
      .if eax < edi
        add ebx, eax
      .else
        mov ebx, -1
      .endif
    .endif
    .if ebx >= [xsi].dCount
      mov ebx, -1
    .else
      OCall xsi.GetBoxes, ebx, addr Boxes
      mov eax, sdX
      mov ecx, sdY
      .if SDWORD ptr eax >= Boxes.Check.left && SDWORD ptr eax < Boxes.Check.right && \
          SDWORD ptr ecx >= Boxes.Check.top && SDWORD ptr ecx < Boxes.Check.bottom
        mov dHit, LVHT_ONITEMSTATEICON
      .elseif SDWORD ptr eax >= Boxes.Icon.left && SDWORD ptr eax < Boxes.Icon.right && \
              SDWORD ptr ecx >= Boxes.Icon.top && SDWORD ptr ecx < Boxes.Icon.bottom
        mov dHit, LVHT_ONITEMICON
      .elseif SDWORD ptr eax >= Boxes.Select.left && SDWORD ptr eax < Boxes.Select.right
        mov dHit, LVHT_ONITEMLABEL
      .endif
      .if [xsi].dView == LV_VIEW_DETAILS && (dHit == LVHT_ONITEMLABEL || dHit == LVHT_NOWHERE)
        .if dColumns != FALSE
          xor edi, edi
          .while edi < [xsi].Header.Items.dCount
            OCall xsi.GetColumnRect, ebx, edi, addr Rct
            mov eax, sdX
            .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right
              mov dSub, edi
              .if edi != 0
                mov dHit, LVHT_ONITEMLABEL
              .endif
            .endif
            inc edi
          .endw
        .endif
      .endif
      .if dHit == LVHT_NOWHERE
        mov ebx, -1
      .endif
    .endif
  .endif
  mov xdi, pInfo
  .if xdi != NULL
    m2m [xdi].LVHITTESTINFO.flags, dHit, eax
    m2m [xdi].LVHITTESTINFO.iSubItem, dSub, eax
    mov [xdi].LVHITTESTINFO.iItem, ebx
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.FitColumn
; Purpose:    Make a column as wide as its texts.
; Arguments:  Arg1: Column.
;             Arg2: TRUE = the text of the header too.
; Return:     eax = TRUE if succeeded.

Method NeoListView.FitColumn, uses xbx xdi xsi, dSub:DWORD, dHeader:DWORD
  SetObject xsi
  OCall [xsi].Header::NeoHeader.GetItem, dSub
  .if xax != NULL
    mov xdi, xax
    mov ebx, $32($OCall(xsi.MeasureColumn, dSub))
    .if dHeader != FALSE
      OCall xsi.GetTextWidth, addr [xdi].NEO_HEADER_ITEM.cText
      mov edi, eax
      OCall xsi.Scale, 2*8 + 16                         ;Space and sort arrow of the header
      add eax, edi
      sMax ebx, eax, ebx
      ;The last column takes the rest of the view
      OCall [xsi].Header::NeoHeader.GetItem, dSub
      mov ecx, [xsi].Header.Items.dCount
      dec ecx
      .if ecx == [xax].NEO_HEADER_ITEM.dOrder
        mov edi, [xsi].View.right
        sub edi, [xsi].View.left
        add edi, [xax].NEO_HEADER_ITEM.sdWidth
        OCall [xsi].Header::NeoHeader.GetTotalWidth
        sub edi, eax
        sMax ebx, edi, ebx
      .endif
    .endif
    OCall [xsi].Header::NeoHeader.SetWidth, dSub, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.FreeCells
; Purpose:    Free the texts of some cells.
; Arguments:  Arg1: -> NEO_LIST_ROW.
;             Arg2: First column.
;             Arg3: Number of columns.
; Return:     Nothing.

Method NeoListView.FreeCells, uses xbx xdi xsi, pRow:PNEO_LIST_ROW, dFirst:DWORD, dNumber:DWORD
  mov xbx, pRow
  mov esi, dFirst
  mov edi, dNumber
  .while edi != 0 && esi < [xbx].NEO_LIST_ROW.dCells
    mov eax, esi
    shl eax, $Log2(sizeof(NEO_LIST_CELL))
    add xax, [xbx].NEO_LIST_ROW.pCells
    mov xcx, [xax].NEO_LIST_CELL.pText
    m2z [xax].NEO_LIST_CELL.pText
    mov [xax].NEO_LIST_CELL.sdImage, I_IMAGENONE
    .if xcx != LPSTR_TEXTCALLBACK
      invoke StrDispose, xcx
    .endif
    inc esi
    dec edi
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetAccess
; Purpose:    Describe the control or an item for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoListView.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local Rct:RECT, Item:LVITEM, dSub:DWORD, cText[NEO_TEXT_MAX]:CHR, cName[256]:CHR

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  m2m [xbx].dParts, [xsi].dCount, eax
  mov edi, [xbx].dPart
  .if edi == 0
    .if [xbx].pName != NULL
      or [xbx].dFlags, NAF_NAME
      OCall xsi.GetLabelName, [xbx].pName
    .endif
    mov [xbx].dType, UIA_ListControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    .if !([xsi].dStyle & LVS_SINGLESEL)
      or [xbx].dFlags, NAF_MULTISELECT
    .endif
    mov edi, [xsi].dFocus
    .if edi < [xsi].dCount
      and [xbx].dFlags, not NAF_FOCUSED                 ;The item has it
      OCall xsi.GetState, edi
      .if eax & LVIS_SELECTED
        inc edi
        mov [xbx].sdValue, edi
      .endif
    .endif
  .else
    dec edi
    mov [xbx].dType, UIA_ListItemControlTypeId
    mov [xbx].dPatterns, NAP_SELECT
    .if edi != [xsi].dFocus
      and [xbx].dFlags, not NAF_FOCUSED
    .endif
    OCall xsi.GetState, edi
    .if eax & LVIS_SELECTED
      mov [xbx].sdValue, BST_CHECKED
    .endif
    .if [xsi].dExStyle & LVS_EX_CHECKBOXES
      or [xbx].dPatterns, NAP_TOGGLE
      .if eax & 2000h
        mov [xbx].sdMin, BST_CHECKED
      .endif
    .endif
    OCall xsi.Update
    OCall xsi.GetCellRect, edi, addr Rct
    invoke IntersectRect, addr [xbx].Bounds, addr Rct, addr [xsi].View
    .if eax == FALSE
      or [xbx].dFlags, NAF_OFFSCREEN
    .endif
    .if [xbx].pName != NULL && edi < [xsi].dCount
      ;The texts of all columns
      OCall xsi.GetDisp, edi, 0, LVIF_TEXT, addr Item, addr cText
      invoke StrCCopy, addr cName, addr cText, 255
      .if [xsi].dView == LV_VIEW_DETAILS
        mov dSub, 1
        .while TRUE
          mov eax, dSub
          .break .if eax >= [xsi].Header.Items.dCount
          OCall xsi.GetDisp, edi, dSub, LVIF_TEXT, addr Item, addr cText
          .if cText[0] != 0
            invoke StrCCat, addr cName, $OfsCStr("; "), 255
            invoke StrCCat, addr cName, addr cText, 255
          .endif
          inc dSub
        .endw
      .endif
      lea xax, cName
      mov xdi, xax
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, xdi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetBand
; Purpose:    Return the area that the mouse has marked.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoListView.GetBand, uses xbx, pRect:PRECT
  local sdX:SDWORD, sdY:SDWORD

  SetObject xcx
  mov xbx, pRect
  mov eax, [xcx].sdBandX
  sub eax, [xcx].sdLeft
  mov sdX, eax
  mov eax, [xcx].dTopRow
  imul eax, [xcx].dRowHeight
  neg eax
  add eax, [xcx].sdBandY
  mov sdY, eax
  sMin [xcx].BandEnd.x, sdX, eax
  mov [xbx].RECT.left, eax
  sMax [xcx].BandEnd.x, sdX, eax
  mov [xbx].RECT.right, eax
  sMin [xcx].BandEnd.y, sdY, eax
  mov [xbx].RECT.top, eax
  sMax [xcx].BandEnd.y, sdY, eax
  mov [xbx].RECT.bottom, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetBoxes
; Purpose:    Compute the areas of an item: check box, image and text.
; Arguments:  Arg1: Index of the item.
;             Arg2: -> NEO_LIST_BOXES.
; Return:     Nothing.

Method NeoListView.GetBoxes, uses xbx xdi xsi, dIndex:DWORD, pBoxes:PNEO_LIST_BOXES
  local sdPad:SDWORD, sdX:SDWORD, sdRight:SDWORD, sdSize:SDWORD, Item:LVITEM, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pBoxes
  assume xbx:ptr NEO_LIST_BOXES
  invoke MemZero, xbx, sizeof(NEO_LIST_BOXES)
  OCall xsi.GetCellRect, dIndex, addr [xbx].Bounds
  mov sdPad, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))
  .if [xsi].dView == LV_VIEW_ICON
    ;Image in the center, the text below
    CloneRect [xbx].Select, [xbx].Bounds, xax
    CloneRect [xbx].Label_, [xbx].Bounds, xax
    mov edi, $32($OCall(xsi.Scale, NLV_ICON_GAP))
    mov eax, [xbx].Bounds.left
    add eax, [xbx].Bounds.right
    sub eax, [xsi].NormalSize.x
    sar eax, 1
    mov [xbx].Icon.left, eax
    add eax, [xsi].NormalSize.x
    mov [xbx].Icon.right, eax
    mov eax, [xbx].Bounds.top
    add eax, edi
    add eax, edi
    mov [xbx].Icon.top, eax
    add eax, [xsi].NormalSize.y
    mov [xbx].Icon.bottom, eax
    add eax, edi
    mov [xbx].Label_.top, eax
    sub [xbx].Label_.bottom, edi
    add [xbx].Label_.left, edi
    sub [xbx].Label_.right, edi
    OCall xsi.GetCheckWidth
    .if eax != 0
      sub eax, sdPad
      mov sdSize, eax
      mov ecx, [xbx].Bounds.left
      add ecx, edi
      mov [xbx].Check.left, ecx
      add ecx, eax
      mov [xbx].Check.right, ecx
      mov ecx, [xbx].Bounds.top
      add ecx, edi
      mov [xbx].Check.top, ecx
      add ecx, eax
      mov [xbx].Check.bottom, ecx
    .endif
  .else
    m2m sdRight, [xbx].Bounds.right, eax
    m2m sdX, [xbx].Bounds.left, eax
    .if [xsi].dView == LV_VIEW_DETAILS
      OCall xsi.GetColumnRect, dIndex, 0, addr [xbx].Label_
      m2m sdX, [xbx].Label_.left, eax
      m2m sdRight, [xbx].Label_.right, eax
    .endif
    OCall xsi.GetDisp, dIndex, 0, LVIF_TEXT or LVIF_INDENT, addr Item, addr cText
    mov eax, Item.iIndent
    .if SDWORD ptr eax > 0
      OCall xsi.GetIndentWidth, eax
      add sdX, eax
    .endif
    mov eax, sdPad
    add sdX, eax
    OCall xsi.GetCheckWidth
    .if eax != 0
      mov edi, eax
      sub eax, sdPad
      mov sdSize, eax
      mov ecx, sdX
      mov [xbx].Check.left, ecx
      add ecx, eax
      mov [xbx].Check.right, ecx
      mov ecx, [xbx].Bounds.top
      add ecx, [xbx].Bounds.bottom
      sub ecx, eax
      sar ecx, 1
      mov [xbx].Check.top, ecx
      add ecx, eax
      mov [xbx].Check.bottom, ecx
      add sdX, edi
    .endif
    .if [xsi].hImgSmall != 0
      CloneRect [xbx].Icon, [xbx].Bounds, xax
      mov eax, sdX
      mov [xbx].Icon.left, eax
      add eax, [xsi].SmallSize.x
      mov [xbx].Icon.right, eax
      mov edi, eax
      OCall xsi.Scale, NEO_VIEW_PADDING
      add eax, edi
      mov sdX, eax
    .endif
    CloneRect [xbx].Label_, [xbx].Bounds, xax
    CloneRect [xbx].Select, [xbx].Bounds, xax
    m2m [xbx].Label_.left, sdX, eax
    mov eax, sdRight
    sub eax, sdPad
    sMax eax, sdX, eax
    mov [xbx].Label_.right, eax
    .if [xsi].dView == LV_VIEW_DETAILS && ([xsi].dExStyle & LVS_EX_FULLROWSELECT)
      m2m [xbx].Select.left, [xsi].View.left, eax
      m2m [xbx].Select.right, [xsi].View.right, eax
    .else
      mov edi, $32($OCall(xsi.GetTextWidth, addr cText))
      OCall xsi.Scale, 3
      add edi, eax
      mov ecx, sdX
      sub ecx, eax
      mov [xbx].Select.left, ecx
      add edi, sdX
      sMin edi, sdRight, edi
      mov [xbx].Select.right, edi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetCell
; Purpose:    Return a cell of an item.
; Arguments:  Arg1: Index of the item.
;             Arg2: Column.
;             Arg3: TRUE = create it if it is missing.
; Return:     xax -> NEO_LIST_CELL or NULL.

Method NeoListView.GetCell, uses xbx xdi xsi, dIndex:DWORD, dSub:DWORD, dCreate:DWORD
  SetObject xsi
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov xbx, xax
    assume xbx:ptr NEO_LIST_ROW
    mov eax, dSub
    .if eax >= [xbx].dCells
      .if dCreate == FALSE
        xor eax, eax
        ExitMethod
      .endif
      OCall [xsi].Header::NeoHeader.OnGetItemCount, 0, 0
      mov ecx, dSub
      inc ecx
      uMax eax, ecx, edi                                ;Room for all columns
      mov eax, sizeof(NEO_LIST_CELL)
      mul edi
      MemAlloc eax, MEM_INIT_ZERO
      .if xax == NULL
        ExitMethod
      .endif
      mov xsi, xax
      .if [xbx].pCells != NULL
        mov eax, sizeof(NEO_LIST_CELL)
        mul [xbx].dCells
        invoke MemClone, xsi, [xbx].pCells, eax
        MemFree [xbx].pCells
      .endif
      mov [xbx].pCells, xsi
      mov eax, [xbx].dCells
      mov [xbx].dCells, edi
      ;New cells of the columns have no image
      .while eax < edi
        .if eax != 0
          mov ecx, eax
          shl ecx, $Log2(sizeof(NEO_LIST_CELL))
          lea xdx, [xsi + xcx]
          mov [xdx].NEO_LIST_CELL.sdImage, I_IMAGENONE
        .endif
        inc eax
      .endw
    .endif
    mov eax, dSub
    shl eax, $Log2(sizeof(NEO_LIST_CELL))
    add xax, [xbx].pCells
    assume xbx:NOTHING
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetCellRect
; Purpose:    Return the area of an item. It can be outside of the view.
; Arguments:  Arg1: Index of the item.
;             Arg2: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoListView.GetCellRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local dRow:DWORD, dColumn:DWORD

  SetObject xsi
  mov xbx, pRect
  m2m dRow, dIndex, eax
  m2z dColumn
  mov ecx, [xsi].dView
  .if ecx == LV_VIEW_LIST
    mov edi, $32($OCall(xsi.GetPageRows))
    mov eax, dIndex
    xor edx, edx
    div edi
    mov dColumn, eax
    mov dRow, edx
  .elseif ecx != LV_VIEW_DETAILS
    mov edi, $32($OCall(xsi.GetColumns))
    mov eax, dIndex
    xor edx, edx
    div edi
    mov dRow, eax
    mov dColumn, edx
  .endif
  mov eax, dRow
  .if [xsi].dView != LV_VIEW_LIST
    sub eax, [xsi].dTopRow
  .endif
  imul eax, [xsi].dRowHeight
  add eax, [xsi].View.top
  mov [xbx].RECT.top, eax
  add eax, [xsi].dRowHeight
  mov [xbx].RECT.bottom, eax
  .if [xsi].dView == LV_VIEW_DETAILS
    OCall xsi.GetExtent
  .else
    OCall xsi.GetCellWidth
  .endif
  mov ecx, eax
  imul eax, dColumn
  add eax, [xsi].View.left
  sub eax, [xsi].sdLeft
  mov [xbx].RECT.left, eax
  add eax, ecx
  mov [xbx].RECT.right, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetCellWidth
; Purpose:    Return the width of a cell. It is not used by the report view.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoListView.GetCellWidth, uses xbx xdi xsi
  SetObject xsi
  .if [xsi].dView == LV_VIEW_ICON
    mov eax, [xsi].sdSpaceX
    .if eax == 0
      OCall xsi.Scale, NLV_ICON_SPACE
      add eax, [xsi].NormalSize.x
    .endif
    ExitMethod
  .endif
  mov eax, [xsi].sdUserWidth
  .if eax == 0
    .if [xsi].sdAutoWidth == 0
      OCall xsi.MeasureColumn, 0
      .if eax == 0
        inc eax
      .endif
      mov [xsi].sdAutoWidth, eax
    .endif
    mov ebx, [xsi].sdAutoWidth
    mov edi, $32($OCall(xsi.Scale, NLV_CELL_MIN))
    sMax ebx, edi, ebx
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetCheckWidth
; Purpose:    Return the space for the check box or the state image.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoListView.GetCheckWidth, uses xsi
  SetObject xsi
  .if [xsi].hImgState != 0
    OCall xsi.Scale, NEO_VIEW_PADDING
    add eax, [xsi].StateSize.x
  .elseif [xsi].dExStyle & LVS_EX_CHECKBOXES
    OCall xsi.Scale, NEO_VIEW_CHECK + NEO_VIEW_PADDING
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetColumnRect
; Purpose:    Return the area of a column of the report view.
; Arguments:  Arg1: Index of the item.
;             Arg2: Column.
;             Arg3: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoListView.GetColumnRect, uses xbx xsi, dIndex:DWORD, dSub:DWORD, pRect:PRECT
  local Rct:RECT

  SetObject xsi
  mov xbx, pRect
  OCall xsi.GetCellRect, dIndex, xbx
  OCall [xsi].Header::NeoHeader.GetItemRect, dSub, addr Rct
  .if eax != FALSE
    mov eax, [xsi].View.left
    mov ecx, eax
    add eax, Rct.left
    add ecx, Rct.right
    mov [xbx].RECT.left, eax
    mov [xbx].RECT.right, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetColumns
; Purpose:    Return how many cells are side by side in the view.
; Arguments:  None.
; Return:     eax = Number, at least 1.

Method NeoListView.GetColumns, uses xbx xsi
  SetObject xsi
  mov eax, 1
  .if [xsi].dView != LV_VIEW_DETAILS
    mov ebx, $32($OCall(xsi.GetCellWidth))
    mov eax, [xsi].View.right
    sub eax, [xsi].View.left
    cdq
    idiv ebx
    .if SDWORD ptr eax < 1
      mov eax, 1
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetDisp
; Purpose:    Collect the values of a cell. What the control does not have is asked from the parent.
; Arguments:  Arg1: Index of the item.
;             Arg2: Column.
;             Arg3: LVIF_xxx.
;             Arg4: -> LVITEM.
;             Arg5: -> Buffer with NEO_TEXT_MAX characters or NULL.
; Return:     Nothing.

Method NeoListView.GetDisp, uses xbx xdi xsi, dIndex:DWORD, dSub:DWORD, dMask:DWORD, pItem:POINTER, pBuffer:PSTRING
  local Info:NMLVDISPINFO, dAsk:DWORD, pCell:POINTER

  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr LVITEM
  invoke MemZero, xbx, sizeof(LVITEM)
  m2m [xbx].mask_, dMask, eax
  m2m [xbx].iItem, dIndex, eax
  m2m [xbx].iSubItem, dSub, eax
  mov [xbx].iImage, I_IMAGENONE
  mov xax, pBuffer
  .if xax != NULL
    mov [xbx].pszText, xax
    mov [xbx].cchTextMax, NEO_TEXT_MAX
    mov CHR ptr [xax], 0
  .endif
  m2z dAsk
  OCall xsi.GetItem, dIndex
  .if xax == NULL
    .if dSub == 0
      m2z [xbx].iImage                                  ;If the parent does not know about images
    .endif
    m2m dAsk, dMask, eax                                ;LVS_OWNERDATA
    .if [xsi].dCallback == 0
      and dAsk, not LVIF_STATE
    .endif
  .else
    mov xdi, xax
    m2m [xbx].lParam, [xdi].NEO_LIST_ROW.lParam, xax
    mov pCell, $OCall(xsi.GetCell, dIndex, dSub, FALSE)
    .if (dMask & LVIF_TEXT) && pBuffer != NULL && xax != NULL
      mov xax, [xax].NEO_LIST_CELL.pText
      .if xax == LPSTR_TEXTCALLBACK
        or dAsk, LVIF_TEXT
      .elseif xax != NULL
        invoke StrCCopy, pBuffer, xax, NEO_TEXT_MAX - 1
      .endif
    .endif
    .if dMask & LVIF_IMAGE
      mov xax, pCell
      .if xax != NULL
        mov eax, [xax].NEO_LIST_CELL.sdImage
        mov [xbx].iImage, eax
        .if eax == I_IMAGECALLBACK
          or dAsk, LVIF_IMAGE
        .endif
      .elseif dSub == 0
        m2z [xbx].iImage
      .endif
    .endif
    .if dMask & LVIF_INDENT
      mov eax, [xdi].NEO_LIST_ROW.sdIndent
      mov [xbx].iIndent, eax
      .if eax == I_INDENTCALLBACK
        or dAsk, LVIF_INDENT
      .endif
    .endif
    .if (dMask & LVIF_STATE) && [xsi].dCallback != 0
      or dAsk, LVIF_STATE
    .endif
  .endif
  .if dAsk != 0
    invoke MemClone, addr Info.item, xbx, sizeof(LVITEM)
    m2m Info.item.mask_, dAsk, eax
    m2m Info.item.stateMask, [xsi].dCallback, eax
    OCall xsi.SendNotify, addr Info, LVN_GETDISPINFO
    .if (dAsk & LVIF_TEXT) && pBuffer != NULL
      mov xax, Info.item.pszText
      .if xax != pBuffer
        .if xax != NULL && xax != LPSTR_TEXTCALLBACK
          invoke StrCCopy, pBuffer, xax, NEO_TEXT_MAX - 1
        .else
          mov xax, pBuffer
          mov CHR ptr [xax], 0
        .endif
      .endif
      .if Info.item.mask_ & LVIF_DI_SETITEM
        OCall xsi.SetCellText, dIndex, dSub, pBuffer
      .endif
    .endif
    .if dAsk & LVIF_IMAGE
      m2m [xbx].iImage, Info.item.iImage, eax
    .endif
    .if dAsk & LVIF_INDENT
      m2m [xbx].iIndent, Info.item.iIndent, eax
    .endif
    .if dAsk & LVIF_STATE
      mov eax, Info.item.state
      and eax, [xsi].dCallback
      mov [xbx].state, eax
    .endif
  .endif
  OCall xsi.GetState, dIndex
  mov ecx, [xsi].dCallback
  not ecx
  and eax, ecx
  or [xbx].state, eax
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetExtent
; Purpose:    Return the width of the content.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoListView.GetExtent, uses xbx xsi
  SetObject xsi
  xor eax, eax
  mov ecx, [xsi].dView
  .if ecx == LV_VIEW_DETAILS
    OCall [xsi].Header::NeoHeader.GetTotalWidth
  .elseif ecx == LV_VIEW_LIST
    mov ebx, $32($OCall(xsi.GetPageRows))
    mov eax, [xsi].dCount
    add eax, ebx
    dec eax
    xor edx, edx
    div ebx
    mov ebx, eax
    OCall xsi.GetCellWidth
    imul eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetFormat
; Purpose:    Return the alignment of a column.
; Arguments:  Arg1: Column.
; Return:     eax = DT_LEFT, DT_CENTER or DT_RIGHT.

Method NeoListView.GetFormat, uses xsi, dSub:DWORD
  SetObject xsi
  xor edx, edx
  .if [xsi].dView == LV_VIEW_DETAILS
    OCall [xsi].Header::NeoHeader.GetItem, dSub
    xor edx, edx
    .if xax != NULL
      mov eax, [xax].NEO_HEADER_ITEM.dFormat
      and eax, HDF_JUSTIFYMASK
      .if eax == HDF_RIGHT
        mov edx, DT_RIGHT
      .elseif eax == HDF_CENTER
        mov edx, DT_CENTER
      .endif
    .endif
  .endif
  mov eax, edx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetHeadHeight
; Purpose:    Return the height of the header.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoListView.GetHeadHeight, uses xsi
  local IdealSize:POINT

  SetObject xsi
  xor eax, eax
  .if [xsi].dView == LV_VIEW_DETAILS && !([xsi].dStyle & LVS_NOCOLUMNHEADER) && [xsi].Header.hWnd != 0
    OCall [xsi].Header::NeoHeader.GetIdealSize, addr IdealSize
    mov eax, IdealSize.y
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetIndentWidth
; Purpose:    Return the width of an indent.
; Arguments:  Arg1: Number of steps.
; Return:     eax = Width in pixels.

Method NeoListView.GetIndentWidth, uses xbx xsi, dSteps:DWORD
  SetObject xsi
  mov ebx, [xsi].SmallSize.x                            ;One image
  .if ebx == 0
    mov ebx, $32($OCall(xsi.Scale, 16))
  .endif
  mov eax, dSteps
  imul eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetItem
; Purpose:    Return an item.
; Arguments:  Arg1: Index of the item.
; Return:     xax -> NEO_LIST_ROW or NULL if the index is wrong or the application has the data.

Method NeoListView.GetItem,, dIndex:DWORD
  SetObject xcx
  mov edx, dIndex
  xor eax, eax
  .if edx < [xcx].Items.dCount
    OCall [xcx].Items::DataCollection.ItemAt, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetRowCount
; Purpose:    Return the number of rows.
; Arguments:  None.
; Return:     eax = Number of rows.

Method NeoListView.GetRowCount, uses xbx xsi
  SetObject xsi
  mov eax, [xsi].dCount
  mov ecx, [xsi].dView
  .if ecx == LV_VIEW_LIST                               ;Only horizontal scrolling
    OCall xsi.GetPageRows
    uMin eax, [xsi].dCount, eax
  .elseif ecx != LV_VIEW_DETAILS
    mov ebx, $32($OCall(xsi.GetColumns))
    mov eax, [xsi].dCount
    add eax, ebx
    dec eax
    xor edx, edx
    div ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetRowHeight
; Purpose:    Return the height of a row or cell.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoListView.GetRowHeight, uses xbx xsi
  SetObject xsi
  .if [xsi].dView == LV_VIEW_ICON
    mov eax, [xsi].sdSpaceY
    .if eax == 0
      mov ebx, $32($OCall(xsi.GetTextHeight))
      shl ebx, 1                                        ;2 lines
      add ebx, [xsi].NormalSize.y
      OCall xsi.Scale, 4*NLV_ICON_GAP
      add eax, ebx
    .endif
  .else
    mov ebx, $32($ACall(xsi.GetRowHeight))
    OCall xsi.Scale, 4
    .if [xsi].hImgSmall != 0
      add eax, [xsi].SmallSize.y
      sMax ebx, eax, ebx
    .endif
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetState
; Purpose:    Return the state that the control keeps.
; Arguments:  Arg1: Index of the item.
; Return:     eax = LVIS_xxx.

Method NeoListView.GetState, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  xor ebx, ebx
  .if [xsi].dStyle & LVS_OWNERDATA
    mov eax, dIndex
    mov xcx, [xsi].pSelBits
    .if xcx != NULL && eax < [xsi].dCount
      mov edx, eax
      shr edx, 5
      and eax, 31
      bt DWORD ptr [xcx + sizeof(DWORD)*xdx], eax
      .if CARRY?
        mov ebx, LVIS_SELECTED
      .endif
    .endif
  .else
    OCall xsi.GetItem, dIndex
    .if xax != NULL
      mov ebx, [xax].NEO_LIST_ROW.dState
    .endif
  .endif
  mov eax, dIndex
  .if eax == [xsi].dFocus && eax < [xsi].dCount
    or ebx, LVIS_FOCUSED
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.GetStep
; Purpose:    Return the way of the focus for a key.
; Arguments:  Arg1: Virtual key code.
; Return:     eax = Step or 0 if the key scrolls only.

Method NeoListView.GetStep, uses xbx xdi xsi, dKey:DWORD
  SetObject xsi
  mov ebx, dKey
  mov eax, 1
  mov ecx, [xsi].dView
  .if ecx == LV_VIEW_DETAILS
    .if ebx == VK_LEFT || ebx == VK_RIGHT
      mov eax, 30
      .if ebx == VK_LEFT
        neg eax
      .endif
      OCall xsi.Scale, eax
      add eax, [xsi].sdLeft
      mov ebx, eax
      OCall xsi.SetLeft, ebx
      xor eax, eax
      ExitMethod
    .elseif ebx == VK_PRIOR || ebx == VK_NEXT
      OCall xsi.GetPageRows
    .endif
  .elseif ecx == LV_VIEW_LIST
    .if ebx != VK_UP && ebx != VK_DOWN
      OCall xsi.GetPageRows
    .endif
  .else
    .if ebx != VK_LEFT && ebx != VK_RIGHT
      mov edi, $32($OCall(xsi.GetColumns))
      mov eax, edi
      .if ebx == VK_PRIOR || ebx == VK_NEXT
        OCall xsi.GetPageRows
        imul eax, edi
      .endif
    .endif
  .endif
  .if ebx == VK_UP || ebx == VK_LEFT || ebx == VK_PRIOR
    neg eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.MeasureColumn
; Purpose:    Return the width that a column needs for its items. Of a long list only the first items are
;             measured.
; Arguments:  Arg1: Column.
; Return:     eax = Width in pixels.

Method NeoListView.MeasureColumn, uses xbx xdi xsi, dSub:DWORD
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, dLength:DWORD, dLast:DWORD
  local Item:LVITEM, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  xor edi, edi
  xor ebx, ebx
  mov ecx, NLV_MEASURE
  ;The parent may have to load them: the visible ones
  .if [xsi].dStyle & LVS_OWNERDATA
    mov ebx, [xsi].dTopRow
    OCall xsi.GetPageRows
    lea ecx, [eax + ebx + 1]
  .endif
  uMin ecx, [xsi].dCount, ecx
  mov dLast, ecx
  .while ebx < dLast
    OCall xsi.GetDisp, ebx, dSub, LVIF_TEXT or LVIF_INDENT, addr Item, addr cText
    mov dLength, $32($invoke(StrLength, addr cText))
    m2z TextSize.x
    invoke GetTextExtentPoint32, hDC, addr cText, dLength, addr TextSize
    mov eax, Item.iIndent
    .if eax != 0 && dSub == 0
      OCall xsi.GetIndentWidth, eax
      add TextSize.x, eax
    .endif
    sMax edi, TextSize.x, edi
    inc ebx
  .endw
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  OCall xsi.Scale, 3*NEO_VIEW_PADDING
  add edi, eax
  .if dSub == 0
    .if [xsi].hImgSmall != 0
      OCall xsi.Scale, NEO_VIEW_PADDING
      add edi, eax
      add edi, [xsi].SmallSize.x
    .endif
    OCall xsi.GetCheckWidth
    add edi, eax
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.MoveBand
; Purpose:    The mouse marks an area: select the items in it.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoListView.MoveBand, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Band:RECT, Rct:RECT, Boxes:NEO_LIST_BOXES

  SetObject xsi
  .if [xsi].dBand == FALSE
    mov [xsi].dBand, TRUE
    mov eax, [xsi].sdDragX
    add eax, [xsi].sdLeft
    mov [xsi].sdBandX, eax
    mov eax, [xsi].dTopRow
    imul eax, [xsi].dRowHeight
    add eax, [xsi].sdDragY
    mov [xsi].sdBandY, eax
  .endif
  m2m [xsi].BandEnd.x, sdX, eax
  m2m [xsi].BandEnd.y, sdY, eax
  mov ebx, [xsi].dTopRow
  mov eax, sdY
  .if SDWORD ptr eax < [xsi].View.top
    dec ebx
    OCall xsi.SetTopRow, ebx
  .elseif SDWORD ptr eax >= [xsi].View.bottom
    inc ebx
    OCall xsi.SetTopRow, ebx
  .endif
  OCall xsi.GetBand, addr Band
  xor ebx, ebx
  .while ebx < [xsi].dCount
    OCall xsi.GetCellRect, ebx, addr Rct
    xor edi, edi
    mov eax, Rct.top
    mov ecx, Rct.bottom
    .if SDWORD ptr eax < Band.bottom && SDWORD ptr ecx > Band.top
      .if [xsi].dView == LV_VIEW_DETAILS && !([xsi].dExStyle & LVS_EX_FULLROWSELECT)
        OCall xsi.GetBoxes, ebx, addr Boxes
        CloneRect Rct, Boxes.Select, xax
      .endif
      mov eax, Rct.left
      mov ecx, Rct.right
      .if SDWORD ptr eax < Band.right && SDWORD ptr ecx > Band.left
        mov edi, LVIS_SELECTED
      .endif
    .endif
    .if edi != 0 || [xsi].dBandKeep == FALSE
      OCall xsi.ChangeState, ebx, edi, LVIS_SELECTED
    .endif
    inc ebx
  .endw
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.MoveFocus
; Purpose:    The keyboard goes to an item.
; Arguments:  Arg1: Index of the item.
;             Arg2: NVK_xxx.
; Return:     Nothing.

Method NeoListView.MoveFocus, uses xsi, dIndex:DWORD, dKeys:DWORD
  SetObject xsi
  mov eax, dKeys
  .if [xsi].dStyle & LVS_SINGLESEL
    xor eax, eax
  .endif
  .if eax & NVK_SHIFT
    and eax, NVK_CONTROL
    OCall xsi.SelectRange, dIndex, eax
  .elseif eax & NVK_CONTROL
    OCall xsi.ChangeState, dIndex, LVIS_FOCUSED, LVIS_FOCUSED
    OCall xsi.TellFocus
  .else
    OCall xsi.SelectOnly, dIndex
  .endif
  OCall xsi.ShowItem, dIndex
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnApproxRect
; Purpose:    Event procedure for LVM_APPROXIMATEVIEWRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = LOWORD width, HIWORD height.

Method NeoListView.OnApproxRect, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov ebx, DWORD ptr wParam
  .if ebx == -1
    mov ebx, [xsi].dCount
  .endif
  .if [xsi].dView != LV_VIEW_DETAILS
    mov edi, $32($OCall(xsi.GetColumns))
    lea eax, [ebx + edi - 1]
    xor edx, edx
    div edi
    mov ebx, eax
  .endif
  imul ebx, [xsi].dRowHeight
  OCall xsi.GetHeadHeight
  add ebx, eax
  mov edi, $32($OCall(xsi.Scale, 2*(NEO_VIEW_RING + 1)))
  add ebx, edi
  .if [xsi].dView == LV_VIEW_DETAILS
    OCall xsi.GetExtent
  .else
    OCall xsi.GetCellWidth
  .endif
  add eax, edi
  shl ebx, 16
  or eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnArrange
; Purpose:    Event procedure for LVM_ARRANGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE. The items are always arranged.

Method NeoListView.OnArrange,, wParam:WPARAM, lParam:LPARAM
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnCancelEdit
; Purpose:    Event procedure for LVM_CANCELEDITLABEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnCancelEdit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.EndEdit, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  OCall [xsi].Items::DataCollection.Init, xsi, 64, 256, COL_MAX_CAPACITY
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  OCall xsi.TakeStyle, eax
  ACall xsi.OnCreate, wParam, lParam
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  .if !([xsi].dStyle & LVS_NOSORTHEADER)
    mov Def.dStyle, HDS_BUTTONS
  .endif
  OCall [xsi].Header::NeoHeader.Init, xsi, [xsi].hWnd, addr Def
  OCall xsi.Scrolled
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnDeleteAll
; Purpose:    Event procedure for LVM_DELETEALLITEMS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnDeleteAll, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.DeleteAll, TRUE
  OCall xsi.Changed
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnDeleteColumn
; Purpose:    Event procedure for LVM_DELETECOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnDeleteColumn, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SendMessage, [xsi].Header.hWnd, HDM_DELETEITEM, wParam, 0
  .if eax != FALSE
    .if wParam != 0                                     ;The items keep their own texts
      OCall xsi.ShiftCells, DWORD ptr wParam, -1
    .endif
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnDeleteItem
; Purpose:    Event procedure for LVM_DELETEITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnDeleteItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Header:NMLISTVIEW

  SetObject xsi
  mov ebx, DWORD ptr wParam
  xor eax, eax
  .if ebx < [xsi].dCount
    .if ebx == [xsi].dEditItem
      OCall xsi.EndEdit, FALSE
    .endif
    invoke MemZero, addr Header, sizeof(NMLISTVIEW)
    mov Header.iItem, ebx
    OCall xsi.GetItem, ebx
    mov xdi, xax
    .if xdi != NULL
      m2m Header.lParam, [xdi].NEO_LIST_ROW.lParam, xax
    .endif
    OCall xsi.SendNotify, addr Header, LVN_DELETEITEM
    OCall xsi.GetState, ebx
    .if eax & LVIS_SELECTED
      dec [xsi].dSelCount
    .endif
    .if xdi != NULL
      OCall xsi.FreeCells, xdi, 0, -1
      .if [xdi].NEO_LIST_ROW.pCells != NULL
        MemFree [xdi].NEO_LIST_ROW.pCells
      .endif
      OCall [xsi].Items::DataCollection.DisposeAt, ebx
    .endif
    dec [xsi].dCount
    ;The focus goes to the next item, or to the last one
    mov eax, [xsi].dFocus
    .if eax != -1
      .if eax > ebx || eax >= [xsi].dCount
        dec eax
      .endif
      mov [xsi].dFocus, eax
    .endif
    mov eax, [xsi].dMark
    .if eax != -1 && (eax > ebx || eax >= [xsi].dCount)
      dec [xsi].dMark
    .endif
    m2z [xsi].sdAutoWidth
    OCall xsi.Changed
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message. The parent can free the values of the items.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall xsi.DeleteAll, TRUE
  .if !([xsi].dStyle & LVS_SHAREIMAGELISTS)
    .if [xsi].hImgNormal != 0
      invoke ImageList_Destroy, [xsi].hImgNormal
    .endif
    .if [xsi].hImgSmall != 0
      invoke ImageList_Destroy, [xsi].hImgSmall
    .endif
    .if [xsi].hImgState != 0
      invoke ImageList_Destroy, [xsi].hImgState
    .endif
  .endif
  m2z [xsi].hImgNormal
  m2z [xsi].hImgSmall
  m2z [xsi].hImgState
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnEditLabel
; Purpose:    Event procedure for LVM_EDITLABEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE of the text control or 0.

Method NeoListView.OnEditLabel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax == -1
    OCall xcx.EndEdit, FALSE
    xor eax, eax
  .else
    OCall xcx.BeginEdit, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnEnsure
; Purpose:    Event procedure for LVM_ENSUREVISIBLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnEnsure,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.ShowItem, DWORD ptr wParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnFindItem
; Purpose:    Event procedure for LVM_FINDITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnFindItem,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Find, DWORD ptr wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetBkColor
; Purpose:    Event procedure for LVM_GETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color.

Method NeoListView.OnGetBkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrBack
  .if eax == NEO_CLR_DEFAULT
    OCall xcx.GetColor, NTC_FACE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetCallback
; Purpose:    Event procedure for LVM_GETCALLBACKMASK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetCallback,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCallback
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetColOrder
; Purpose:    Event procedure for LVM_GETCOLUMNORDERARRAY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetColOrder,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].Header.hWnd, HDM_GETORDERARRAY, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetColWidth
; Purpose:    Event procedure for LVM_GETCOLUMNWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width in pixels.

Method NeoListView.OnGetColWidth, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dView == LV_VIEW_DETAILS
    OCall [xsi].Header::NeoHeader.GetItem, DWORD ptr wParam
    .if xax != NULL
      mov eax, [xax].NEO_HEADER_ITEM.sdWidth
    .endif
  .else
    OCall xsi.GetCellWidth
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetColumn
; Purpose:    Event procedure for LVM_GETCOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetColumn, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Item:HDITEM

  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr LVCOLUMN
  invoke MemZero, addr Item, sizeof(HDITEM)
  mov Item.mask_, HDI_FORMAT or HDI_WIDTH or HDI_IMAGE or HDI_ORDER
  .if [xbx].mask_ & LVCF_TEXT
    or Item.mask_, HDI_TEXT
    m2m Item.pszText, [xbx].pszText, xax
    m2m Item.cchTextMax, [xbx].cchTextMax, eax
  .endif
  invoke SendMessage, [xsi].Header.hWnd, HDM_GETITEM, wParam, addr Item
  .if eax != FALSE
    .if [xbx].mask_ & LVCF_FMT
      mov eax, Item.fmt
      and eax, not HDF_STRING
      mov [xbx].fmt, eax
    .endif
    .if [xbx].mask_ & LVCF_WIDTH
      m2m [xbx].cx_, Item.cxy, eax
    .endif
    .if [xbx].mask_ & LVCF_SUBITEM
      m2m [xbx].iSubItem, DWORD ptr wParam, eax
    .endif
    .if [xbx].mask_ & LVCF_IMAGE
      m2m [xbx].iImage, Item.iImage, eax
    .endif
    .if [xbx].mask_ & LVCF_ORDER
      m2m [xbx].iOrder, Item.iOrder, eax
    .endif
    mov eax, TRUE
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetCount
; Purpose:    Event procedure for LVM_GETITEMCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetEdit
; Purpose:    Event procedure for LVM_GETEDITCONTROL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoListView.OnGetEdit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hEdit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetExStyle
; Purpose:    Event procedure for LVM_GETEXTENDEDLISTVIEWSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetExStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dExStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetHeader
; Purpose:    Event procedure for LVM_GETHEADER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoListView.OnGetHeader,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].Header.hWnd
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetHotItem
; Purpose:    Event procedure for LVM_GETHOTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnGetHotItem,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dHotPart
  dec eax
  .if eax >= [xcx].dCount
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetImageList
; Purpose:    Event procedure for LVM_GETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Image list HANDLE or 0.

Method NeoListView.OnGetImageList,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImgNormal
  .if wParam == LVSIL_SMALL
    mov xax, [xcx].hImgSmall
  .elseif wParam == LVSIL_STATE
    mov xax, [xcx].hImgState
  .elseif wParam != LVSIL_NORMAL
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetItem
; Purpose:    Event procedure for LVM_GETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Item:LVITEM, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr LVITEM
  mov eax, [xbx].iItem
  .if eax >= [xsi].dCount
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.GetDisp, [xbx].iItem, [xbx].iSubItem, [xbx].mask_, addr Item, addr cText
  .if [xbx].mask_ & LVIF_TEXT
    .if [xbx].pszText != NULL && [xbx].cchTextMax > 0
      mov edi, [xbx].cchTextMax
      dec edi
      invoke StrCCopy, [xbx].pszText, addr cText, edi
    .endif
  .endif
  .if [xbx].mask_ & LVIF_IMAGE
    m2m [xbx].iImage, Item.iImage, eax
  .endif
  .if [xbx].mask_ & LVIF_INDENT
    m2m [xbx].iIndent, Item.iIndent, eax
  .endif
  .if [xbx].mask_ & LVIF_PARAM
    m2m [xbx].lParam, Item.lParam, xax
  .endif
  .if [xbx].mask_ & LVIF_STATE
    mov eax, Item.state
    and eax, [xbx].stateMask
    mov [xbx].state, eax
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetItemRect
; Purpose:    Event procedure for LVM_GETITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetItemRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Boxes:NEO_LIST_BOXES

  SetObject xsi
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dCount
    OCall xsi.Update
    OCall xsi.GetBoxes, DWORD ptr wParam, addr Boxes
    mov xbx, lParam
    mov eax, [xbx].RECT.left
    .if eax == LVIR_BOUNDS
      CloneRect RECT ptr [xbx], Boxes.Bounds, xax
    .elseif eax == LVIR_ICON
      CloneRect RECT ptr [xbx], Boxes.Icon, xax
    .elseif eax == LVIR_LABEL
      CloneRect RECT ptr [xbx], Boxes.Label_, xax
    .else
      CloneRect RECT ptr [xbx], Boxes.Select, xax
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetItemText
; Purpose:    Event procedure for LVM_GETITEMTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Length of the text.

Method NeoListView.OnGetItemText, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Item:LVITEM, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, lParam
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dCount && [xbx].LVITEM.cchTextMax > 0 && [xbx].LVITEM.pszText != NULL
    OCall xsi.GetDisp, DWORD ptr wParam, [xbx].LVITEM.iSubItem, LVIF_TEXT, addr Item, addr cText
    mov edi, [xbx].LVITEM.cchTextMax
    dec edi
    invoke StrCCopy, [xbx].LVITEM.pszText, addr cText, edi
    invoke StrLength, [xbx].LVITEM.pszText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetMark
; Purpose:    Event procedure for LVM_GETSELECTIONMARK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetMark,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMark
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetNext
; Purpose:    Event procedure for LVM_GETNEXTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnGetNext, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dStep:DWORD

  SetObject xsi
  mov ebx, DWORD ptr wParam
  mov edi, DWORD ptr lParam
  ;Direction
  mov eax, 1
  .if edi & (LVNI_ABOVE or LVNI_BELOW)
    OCall xsi.GetColumns
    .if [xsi].dView == LV_VIEW_LIST
      mov eax, 1
    .endif
  .elseif (edi & (LVNI_TOLEFT or LVNI_TORIGHT)) && [xsi].dView == LV_VIEW_LIST
    OCall xsi.GetPageRows
  .endif
  .if edi & (LVNI_ABOVE or LVNI_TOLEFT or LVNI_PREVIOUS)
    neg eax
  .endif
  mov dStep, eax
  mov eax, edi
  and eax, LVNI_STATEMASK
  .if eax == LVNI_FOCUSED && ebx == -1
    mov eax, [xsi].dFocus                               ;Fast, also in a very long list
    .if eax >= [xsi].dCount
      mov eax, -1
    .endif
    ExitMethod
  .endif
  .while TRUE
    add ebx, dStep
    .if ebx >= [xsi].dCount
      mov eax, -1
      .break
    .endif
    OCall xsi.GetState, ebx
    mov ecx, edi
    and ecx, LVNI_STATEMASK                             ;The bits are the same ones as LVIS_xxx
    and eax, ecx
    .if eax == ecx
      mov eax, ebx
      .break
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetOrigin
; Purpose:    Event procedure for LVM_GETORIGIN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetOrigin,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xdx, lParam
  m2m [xdx].POINT.x, [xcx].sdLeft, eax
  mov eax, [xcx].dTopRow
  imul eax, [xcx].dRowHeight
  mov [xdx].POINT.y, eax
  xor eax, eax
  .if [xcx].dView != LV_VIEW_DETAILS
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetPage
; Purpose:    Event procedure for LVM_GETCOUNTPERPAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items.

Method NeoListView.OnGetPage, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov ebx, $32($OCall(xsi.GetPageRows))
  .if [xsi].dView != LV_VIEW_DETAILS
    OCall xsi.GetColumns
    imul ebx, eax
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetPos
; Purpose:    Event procedure for LVM_GETITEMPOSITION message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetPos, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Boxes:NEO_LIST_BOXES

  SetObject xsi
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dCount
    OCall xsi.Update
    OCall xsi.GetBoxes, DWORD ptr wParam, addr Boxes
    mov xcx, lParam
    m2m [xcx].POINT.x, Boxes.Icon.left, eax
    m2m [xcx].POINT.y, Boxes.Icon.top, eax
    .if [xsi].hImgSmall == 0 && [xsi].dView != LV_VIEW_ICON
      m2m [xcx].POINT.x, Boxes.Label_.left, eax
      m2m [xcx].POINT.y, Boxes.Label_.top, eax
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetSearch
; Purpose:    Event procedure for LVM_GETISEARCHSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Length of the typed text.

Method NeoListView.OnGetSearch, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  lea xbx, [xcx].cSearch
  .if lParam != 0
    invoke StrCopy, lParam, xbx
  .endif
  invoke StrLength, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetSelColumn
; Purpose:    Event procedure for LVM_GETSELECTEDCOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetSelColumn,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dSelColumn
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetSelCount
; Purpose:    Event procedure for LVM_GETSELECTEDCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetSelCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dSelCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetSpacing
; Purpose:    Event procedure for LVM_GETITEMSPACING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width and height of a cell.

Method NeoListView.OnGetSpacing, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov ebx, $32($OCall(xsi.GetCellWidth))
  OCall xsi.GetRowHeight
  shl eax, 16
  or eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetState
; Purpose:    Event procedure for LVM_GETITEMSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = LVIS_xxx.

Method NeoListView.OnGetState, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Item:LVITEM

  SetObject xsi
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dCount
    OCall xsi.GetDisp, DWORD ptr wParam, 0, LVIF_STATE, addr Item, NULL
    mov eax, Item.state
    and eax, DWORD ptr lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetStrWidth
; Purpose:    Event procedure for LVM_GETSTRINGWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width in pixels.

Method NeoListView.OnGetStrWidth,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetTextWidth, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetSubRect
; Purpose:    Event procedure for LVM_GETSUBITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetSubRect, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Boxes:NEO_LIST_BOXES

  SetObject xsi
  mov xbx, lParam
  mov ecx, DWORD ptr wParam
  mov edx, [xbx].RECT.top                               ;Column
  xor eax, eax
  .if ecx < [xsi].dCount && [xsi].dView == LV_VIEW_DETAILS && edx < [xsi].Header.Items.dCount
    OCall xsi.Update
    mov edi, [xbx].RECT.left                            ;LVIR_xxx
    .if [xbx].RECT.top == 0 && edi != LVIR_BOUNDS
      OCall xsi.GetBoxes, DWORD ptr wParam, addr Boxes
      .if edi == LVIR_ICON
        CloneRect RECT ptr [xbx], Boxes.Icon, xax
      .else
        CloneRect RECT ptr [xbx], Boxes.Label_, xax
      .endif
    .else
      OCall xsi.GetColumnRect, DWORD ptr wParam, [xbx].RECT.top, xbx
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetTextBk
; Purpose:    Event procedure for LVM_GETTEXTBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetTextBk,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrTextBk
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetTextColor
; Purpose:    Event procedure for LVM_GETTEXTCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Color.

Method NeoListView.OnGetTextColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrText
  .if eax == NEO_CLR_DEFAULT
    OCall xcx.GetColor, NTC_TEXT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetTop
; Purpose:    Event procedure for LVM_GETTOPINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index.

Method NeoListView.OnGetTop, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  xor eax, eax
  .if [xsi].dView == LV_VIEW_DETAILS
    mov eax, [xsi].dTopRow
  .elseif [xsi].dView == LV_VIEW_LIST
    mov ebx, $32($OCall(xsi.GetCellWidth))
    OCall xsi.GetPageRows
    mov ecx, eax
    mov eax, [xsi].sdLeft
    xor edx, edx
    div ebx
    imul eax, ecx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetView
; Purpose:    Event procedure for LVM_GETVIEW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoListView.OnGetView,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dView
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnGetViewRect
; Purpose:    Event procedure for LVM_GETVIEWRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnGetViewRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov xbx, lParam
  mov eax, [xsi].dTopRow
  imul eax, [xsi].dRowHeight
  neg eax
  add eax, [xsi].View.top
  mov [xbx].RECT.top, eax
  mov eax, [xsi].View.left
  sub eax, [xsi].sdLeft
  mov [xbx].RECT.left, eax
  OCall xsi.GetRowCount
  imul eax, [xsi].dRowHeight
  add eax, [xbx].RECT.top
  mov [xbx].RECT.bottom, eax
  OCall xsi.GetExtent
  .if eax == 0
    mov eax, [xsi].View.right
    sub eax, [xsi].View.left
  .endif
  add eax, [xbx].RECT.left
  mov [xbx].RECT.right, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnHitTest
; Purpose:    Event procedure for LVM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnHitTest, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.FindPlace, [xbx].LVHITTESTINFO.pt.x, [xbx].LVHITTESTINFO.pt.y, xbx, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnInsertColumn
; Purpose:    Event procedure for LVM_INSERTCOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnInsertColumn, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Item:HDITEM

  SetObject xsi
  OCall xsi.TakeColumn, lParam, addr Item
  .if !(Item.mask_ & HDI_FORMAT)
    or Item.mask_, HDI_FORMAT
    mov Item.fmt, HDF_LEFT or HDF_STRING
  .endif
  mov ebx, [xsi].Header.Items.dCount                    ;Before
  invoke SendMessage, [xsi].Header.hWnd, HDM_INSERTITEM, wParam, addr Item
  mov edi, eax
  .if eax != -1
    .if edi != 0 && edi < ebx
      OCall xsi.ShiftCells, edi, 1
    .endif
    OCall xsi.Changed
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnInsertItem
; Purpose:    Event procedure for LVM_INSERTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnInsertItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Header:NMLISTVIEW, Item:LVITEM, cText[NEO_TEXT_MAX]:CHR, dLow:DWORD, dHigh:DWORD, dMiddle:DWORD

  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr LVITEM
  .if ([xsi].dStyle & LVS_OWNERDATA) || [xbx].iSubItem != 0
    mov eax, -1
    ExitMethod
  .endif
  mov eax, [xbx].iItem
  uMin eax, [xsi].dCount, eax
  mov dLow, eax

  ;Place for a sorted view
  mov xax, [xbx].pszText
  .if ([xsi].dStyle & (LVS_SORTASCENDING or LVS_SORTDESCENDING)) && ([xbx].mask_ & LVIF_TEXT) && \
      xax != NULL && xax != LPSTR_TEXTCALLBACK
    m2z dLow
    m2m dHigh, [xsi].dCount, eax
    .while TRUE
      mov eax, dLow
      .break .if eax >= dHigh
      add eax, dHigh
      shr eax, 1
      mov dMiddle, eax
      OCall xsi.GetDisp, dMiddle, 0, LVIF_TEXT, addr Item, addr cText
      invoke lstrcmpi, [xbx].pszText, addr cText
      .if [xsi].dStyle & LVS_SORTDESCENDING
        neg eax
      .endif
      mov ecx, dMiddle
      .if SDWORD ptr eax < 0
        mov dHigh, ecx
      .else
        inc ecx
        mov dLow, ecx
      .endif
    .endw
  .endif

  MemAlloc sizeof(NEO_LIST_ROW), MEM_INIT_ZERO
  .if xax == NULL
    mov eax, -1
    ExitMethod
  .endif
  mov xdi, xax
  .if [xbx].mask_ & LVIF_PARAM
    m2m [xdi].NEO_LIST_ROW.lParam, [xbx].lParam, xax
  .endif
  .if [xbx].mask_ & LVIF_INDENT
    m2m [xdi].NEO_LIST_ROW.sdIndent, [xbx].iIndent, eax
  .endif
  .if [xbx].mask_ & LVIF_STATE
    mov eax, [xbx].state
    and eax, not (LVIS_SELECTED or LVIS_FOCUSED)
    mov [xdi].NEO_LIST_ROW.dState, eax
  .endif
  .if ([xsi].dExStyle & LVS_EX_CHECKBOXES) && !([xdi].NEO_LIST_ROW.dState & LVIS_STATEIMAGEMASK)
    or [xdi].NEO_LIST_ROW.dState, 1000h                 ;Not checked
  .endif
  OCall [xsi].Items::DataCollection.InsertAt, dLow, xdi
  inc [xsi].dCount
  mov eax, dLow
  .if [xsi].dFocus != -1 && [xsi].dFocus >= eax
    inc [xsi].dFocus
  .endif
  .if [xsi].dMark != -1 && [xsi].dMark >= eax
    inc [xsi].dMark
  .endif
  .if [xbx].mask_ & LVIF_TEXT
    OCall xsi.SetCellText, dLow, 0, [xbx].pszText
  .endif
  .if [xbx].mask_ & LVIF_IMAGE
    OCall xsi.GetCell, dLow, 0, TRUE
    .if xax != NULL
      m2m [xax].NEO_LIST_CELL.sdImage, [xbx].iImage, ecx
    .endif
  .endif
  OCall xsi.Changed
  .if [xbx].mask_ & LVIF_STATE
    mov eax, [xbx].state
    and eax, LVIS_SELECTED or LVIS_FOCUSED
    .if eax != 0
      mov edi, eax
      OCall xsi.ChangeState, dLow, edi, edi
    .endif
  .endif
  invoke MemZero, addr Header, sizeof(NMLISTVIEW)
  m2m Header.iItem, dLow, eax
  .if [xbx].mask_ & LVIF_PARAM
    m2m Header.lParam, [xbx].lParam, xax
  .endif
  OCall xsi.SendNotify, addr Header, LVN_INSERTITEM
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  assume xbx:NOTHING
  mov eax, dLow
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnIsVisible
; Purpose:    Event procedure for LVM_ISITEMVISIBLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if a part of the item is visible.

Method NeoListView.OnIsVisible, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  xor eax, eax
  mov ecx, DWORD ptr wParam
  .if ecx < [xsi].dCount
    OCall xsi.Update
    OCall xsi.GetCellRect, DWORD ptr wParam, addr Rct
    invoke IntersectRect, addr Rct, addr Rct, addr [xsi].View
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:NMLVKEYDOWN, dKeys:DWORD

  SetObject xsi
  mov eax, DWORD ptr wParam
  mov Info.wVKey, ax
  m2z Info.flags
  OCall xsi.SendNotify, addr Info, LVN_KEYDOWN
  mov dKeys, $32($OCall(xsi.GetModifiers))
  mov edi, [xsi].dCount
  mov eax, DWORD ptr wParam
  .if eax == VK_RETURN
    OCall xsi.SendNotify, NULL, NM_RETURN
    mov ebx, [xsi].dFocus
    .if ebx < [xsi].dCount
      OCall xsi.Activate, LVN_ITEMACTIVATE, ebx, -1, -1 ;Last call, it can destroy the object
    .endif
  .elseif eax == VK_F2
    .if [xsi].dStyle & LVS_EDITLABELS
      OCall xsi.BeginEdit, [xsi].dFocus
    .endif
  .elseif eax == VK_ADD && (dKeys & NVK_CONTROL)
    xor ebx, ebx
    .while ebx < [xsi].Header.Items.dCount
      OCall xsi.FitColumn, ebx, FALSE
      inc ebx
    .endw
  .elseif eax == 'A' && (dKeys & NVK_CONTROL)
    .if !([xsi].dStyle & LVS_SINGLESEL)
      OCall xsi.SelectAll, LVIS_SELECTED, LVIS_SELECTED
    .endif
  .elseif edi != 0
    dec edi                                             ;Last item
    mov ebx, [xsi].dFocus
    .if eax == VK_SPACE
      .if ebx <= edi
        invoke GetMessageTime
        sub eax, [xsi].dSearchTime
        .if eax > 1000 || [xsi].cSearch[0] == 0         ;Not a part of a typed text
          .if [xsi].dExStyle & LVS_EX_CHECKBOXES
            OCall xsi.ToggleCheck, ebx
          .elseif (dKeys & NVK_CONTROL) && !([xsi].dStyle & LVS_SINGLESEL)
            OCall xsi.GetState, ebx
            xor eax, LVIS_SELECTED
            mov [xsi].dMark, ebx
            mov edi, eax
            OCall xsi.ChangeState, ebx, edi, LVIS_SELECTED
          .else
            OCall xsi.MoveFocus, ebx, dKeys
          .endif
        .endif
      .endif
      xor eax, eax
      ExitMethod
    .endif

    ;Steps of the arrow keys
    .if eax == VK_HOME
      xor ebx, ebx
    .elseif eax == VK_END
      mov ebx, edi
    .elseif eax == VK_UP || eax == VK_DOWN || eax == VK_PRIOR || eax == VK_NEXT || eax == VK_LEFT || eax == VK_RIGHT
      OCall xsi.GetStep, eax
      .if eax == 0
        ExitMethod
      .endif
      .if ebx > edi
        xor ebx, ebx                                    ;No item had the focus
      .else
        add ebx, eax
        .if SDWORD ptr ebx < 0 || ebx > edi
          mov ecx, DWORD ptr wParam
          .if ecx == VK_PRIOR
            xor ebx, ebx
          .elseif ecx == VK_NEXT
            mov ebx, edi
          .else
            sub ebx, eax                                ;No item in this direction
          .endif
        .endif
      .endif
    .else
      xor eax, eax
      ExitMethod
    .endif
    OCall xsi.MoveFocus, ebx, dKeys
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnKillFocus, wParam, lParam
  invoke KillTimer, [xsi].hWnd, NLV_TIMER_EDIT
  OCall xsi.SendNotify, NULL, NM_KILLFOCUS              ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dCtlState
  and eax, NEOS_FOCUSED
  mov [xsi].dHadFocus, eax                              ;Before the click
  ACall xsi.OnLButtonDown, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message. It comes from the header, the parent gets it too.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Result for the header.

Method NeoListView.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:NMLISTVIEW

  SetObject xsi
  mov xbx, lParam
  mov xax, [xbx].NMHDR.hwndFrom
  .if xax != 0 && xax == [xsi].Header.hWnd
    invoke GetParent, [xsi].hWnd
    mov xdx, xax
    invoke SendMessage, xdx, WM_NOTIFY, wParam, lParam
    mov edi, eax
    invoke MemZero, addr Info, sizeof(NMLISTVIEW)
    mov Info.iItem, -1
    m2m Info.iSubItem, [xbx].NMHEADER.iItem, eax
    mov eax, [xbx].NMHDR.code
    .if eax == HDN_ITEMCHANGED
      OCall xsi.Changed
    .elseif eax == HDN_DIVIDERDBLCLICK
      OCall xsi.FitColumn, Info.iSubItem, FALSE
    .elseif eax == HDN_DROPDOWN
      OCall xsi.SendNotify, addr Info, LVN_COLUMNDROPDOWN
    .elseif eax == HDN_ITEMCLICK
      OCall xsi.EndEdit, TRUE
      OCall xsi.SendNotify, addr Info, LVN_COLUMNCLICK  ;Last call, it can destroy the object
    .endif
    mov eax, edi
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnRButtonDown
; Purpose:    Event procedure for WM_RBUTTONDOWN message. Select the item for a context menu.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnRButtonDown, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    invoke SetFocus, [xsi].hWnd
    PntS2Pnt Pnt, lParam
    mov ebx, $32($OCall(xsi.FindPlace, Pnt.x, Pnt.y, NULL, FALSE))
    .if ebx == -1
      OCall xsi.ClearSelection, -1
    .else
      OCall xsi.GetState, ebx
      .if eax & LVIS_SELECTED
        OCall xsi.ChangeState, ebx, LVIS_FOCUSED, LVIS_FOCUSED
      .else
        OCall xsi.SelectOnly, ebx
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnRButtonUp, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    PntS2Pnt Pnt, lParam
    OCall xsi.FindPlace, Pnt.x, Pnt.y, NULL, FALSE
    mov ebx, eax
    OCall xsi.Activate, NM_RCLICK, ebx, Pnt.x, Pnt.y
    .if eax == 0
      OCall xsi.DefProc, WM_RBUTTONUP, wParam, lParam   ;WM_CONTEXTMENU for the parent
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnRedraw
; Purpose:    Event procedure for LVM_REDRAWITEMS, LVM_UPDATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnRedraw,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnScroll
; Purpose:    Event procedure for LVM_SCROLL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnScroll, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  mov ebx, DWORD ptr wParam
  .if [xsi].dView == LV_VIEW_LIST                       ;Number of columns
    OCall xsi.GetCellWidth
    imul ebx, eax
  .endif
  add ebx, [xsi].sdLeft
  OCall xsi.SetLeft, ebx
  .if [xsi].dRowHeight != 0
    mov eax, DWORD ptr lParam
    cdq
    idiv [xsi].dRowHeight
    add eax, [xsi].dTopRow
    mov ebx, eax
    OCall xsi.SetTopRow, ebx
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetBkColor
; Purpose:    Event procedure for LVM_SETBKCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetBkColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr lParam
  .if eax == CLR_NONE
    mov eax, NEO_CLR_DEFAULT
  .endif
  mov [xsi].dClrBack, eax
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetCallback
; Purpose:    Event procedure for LVM_SETCALLBACKMASK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetCallback,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].dCallback, DWORD ptr wParam, eax
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetColOrder
; Purpose:    Event procedure for LVM_SETCOLUMNORDERARRAY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetColOrder, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SendMessage, [xsi].Header.hWnd, HDM_SETORDERARRAY, wParam, lParam
  mov ebx, eax
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetColWidth
; Purpose:    Event procedure for LVM_SETCOLUMNWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetColWidth,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  movsx eax, SWORD ptr lParam                           ;MAKELPARAM(width, 0)
  mov edx, DWORD ptr wParam
  OCall xcx.SetColumnWidth, edx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetColumn
; Purpose:    Event procedure for LVM_SETCOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetColumn, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Item:HDITEM

  SetObject xsi
  OCall xsi.TakeColumn, lParam, addr Item
  invoke SendMessage, [xsi].Header.hWnd, HDM_SETITEM, wParam, addr Item
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetCount
; Purpose:    Event procedure for LVM_SETITEMCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetCount, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local pBits:POINTER

  SetObject xsi
  .if [xsi].dStyle & LVS_OWNERDATA
    ;One bit for the selection of each item
    mov ebx, DWORD ptr wParam
    shr ebx, 5
    inc ebx
    shl ebx, 2
    MemAlloc ebx, MEM_INIT_ZERO
    .if xax == NULL
      ExitMethod
    .endif
    mov pBits, xax
    .if [xsi].pSelBits != NULL
      mov eax, DWORD ptr wParam
      uMin eax, [xsi].dCount, eax
      shr eax, 5
      inc eax
      shl eax, 2
      invoke MemClone, pBits, [xsi].pSelBits, eax
      MemFree [xsi].pSelBits
    .endif
    m2m [xsi].pSelBits, pBits, xax
    mov eax, DWORD ptr wParam
    .if eax < [xsi].dCount                              ;Shorter: count the selected items again
      mov [xsi].dCount, eax
      .if [xsi].dFocus >= eax
        mov [xsi].dFocus, -1
      .endif
      m2z [xsi].dSelCount
      xor ebx, ebx
      mov xcx, [xsi].pSelBits
      .while ebx < [xsi].dCount
        mov eax, ebx
        mov edx, ebx
        shr edx, 5
        and eax, 31
        bt DWORD ptr [xcx + sizeof(DWORD)*xdx], eax
        adc [xsi].dSelCount, 0
        inc ebx
      .endw
    .endif
    m2m [xsi].dCount, DWORD ptr wParam, eax
    m2z [xsi].sdAutoWidth
    OCall xsi.Changed
    mov eax, DWORD ptr lParam
    .if !(eax & LVSICF_NOSCROLL)
      .if [xsi].dFocus != -1
        OCall xsi.ShowItem, [xsi].dFocus
      .endif
    .endif
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetExStyle
; Purpose:    Event procedure for LVM_SETEXTENDEDLISTVIEWSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous style.

Method NeoListView.OnSetExStyle, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dExStyle
  mov eax, DWORD ptr wParam                             ;Bits to change, 0 = all
  .if eax == 0
    dec eax
  .endif
  mov ecx, eax
  not ecx
  and ecx, ebx
  and eax, DWORD ptr lParam
  or eax, ecx
  mov [xsi].dExStyle, eax
  .if (eax & LVS_EX_CHECKBOXES) && !(ebx & LVS_EX_CHECKBOXES)
    xor edi, edi
    .while edi < [xsi].Items.dCount                     ;Not checked
      OCall xsi.GetItem, edi
      .if !([xax].NEO_LIST_ROW.dState & LVIS_STATEIMAGEMASK)
        or [xax].NEO_LIST_ROW.dState, 1000h
      .endif
      inc edi
    .endw
  .endif
  mov eax, [xsi].Header.dStyle
  and eax, not HDS_DRAGDROP
  .if [xsi].dExStyle & LVS_EX_HEADERDRAGDROP
    or eax, HDS_DRAGDROP
  .endif
  mov [xsi].Header.dStyle, eax
  m2z [xsi].sdAutoWidth
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  .if [xsi].dFocus == -1
    OCall xsi.ChangeState, 0, LVIS_FOCUSED, LVIS_FOCUSED
  .endif
  OCall xsi.SendNotify, NULL, NM_SETFOCUS               ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].sdAutoWidth
  OCall [xsi].Header::NeoHeader.OnSetFont, wParam, lParam
  ACall xsi.OnSetFont, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetImageList
; Purpose:    Event procedure for LVM_SETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoListView.OnSetImageList, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ImgSize:POINT

  SetObject xsi
  m2z ImgSize.x
  m2z ImgSize.y
  .if lParam != 0
    invoke ImageList_GetIconSize, lParam, addr ImgSize.x, addr ImgSize.y
  .endif
  lea xdx, [xsi].hImgNormal
  lea xcx, [xsi].NormalSize
  .if wParam == LVSIL_SMALL
    lea xdx, [xsi].hImgSmall
    lea xcx, [xsi].SmallSize
  .elseif wParam == LVSIL_STATE
    lea xdx, [xsi].hImgState
    lea xcx, [xsi].StateSize
  .elseif wParam != LVSIL_NORMAL
    xor eax, eax
    ExitMethod
  .endif
  mov xbx, HIMAGELIST ptr [xdx]
  m2m HIMAGELIST ptr [xdx], lParam, xax
  m2m [xcx].POINT.x, ImgSize.x, eax
  m2m [xcx].POINT.y, ImgSize.y, eax
  .if wParam == LVSIL_SMALL
    m2m [xsi].Header.hImages, lParam, xax
  .endif
  m2z [xsi].sdAutoWidth
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetItem
; Purpose:    Event procedure for LVM_SETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  assume xbx:ptr LVITEM
  OCall xsi.GetItem, [xbx].iItem
  .if xax != NULL
    mov xdi, xax
    mov eax, [xbx].iSubItem
    .if eax != 0 && eax >= [xsi].Header.Items.dCount
      xor eax, eax
      ExitMethod
    .endif
    .if [xbx].mask_ & LVIF_TEXT
      OCall xsi.SetCellText, [xbx].iItem, [xbx].iSubItem, [xbx].pszText
    .endif
    .if [xbx].mask_ & LVIF_IMAGE
      OCall xsi.GetCell, [xbx].iItem, [xbx].iSubItem, TRUE
      .if xax != NULL
        m2m [xax].NEO_LIST_CELL.sdImage, [xbx].iImage, ecx
      .endif
    .endif
    .if [xbx].iSubItem == 0
      .if [xbx].mask_ & LVIF_PARAM
        m2m [xdi].NEO_LIST_ROW.lParam, [xbx].lParam, xax
      .endif
      .if [xbx].mask_ & LVIF_INDENT
        m2m [xdi].NEO_LIST_ROW.sdIndent, [xbx].iIndent, eax
      .endif
      .if [xbx].mask_ & LVIF_STATE
        OCall xsi.ChangeState, [xbx].iItem, [xbx].state, [xbx].stateMask
      .endif
    .endif
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetItemText
; Purpose:    Event procedure for LVM_SETITEMTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetItemText, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  mov eax, [xbx].LVITEM.iSubItem
  .if eax == 0 || eax < [xsi].Header.Items.dCount
    OCall xsi.SetCellText, DWORD ptr wParam, [xbx].LVITEM.iSubItem, [xbx].LVITEM.pszText
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetMark
; Purpose:    Event procedure for LVM_SETSELECTIONMARK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoListView.OnSetMark, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dMark
  m2m [xsi].dMark, DWORD ptr lParam, eax
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetSelColumn
; Purpose:    Event procedure for LVM_SETSELECTEDCOLUMN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous value.

Method NeoListView.OnSetSelColumn, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dSelColumn
  m2m [xsi].dSelColumn, DWORD ptr wParam, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetSpacing
; Purpose:    Event procedure for LVM_SETICONSPACING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous width and height of a cell of the icon view.

Method NeoListView.OnSetSpacing, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($OCall(xsi.OnGetSpacing, FALSE, 0))
  movzx eax, lParam.DOUBLEWORD.LoWrd
  movzx ecx, lParam.DOUBLEWORD.HiWrd
  .if eax == 0FFFFh                                     ;-1 = standard
    xor eax, eax
  .endif
  .if ecx == 0FFFFh
    xor ecx, ecx
  .endif
  mov [xsi].sdSpaceX, eax
  mov [xsi].sdSpaceY, ecx
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetState
; Purpose:    Event procedure for LVM_SETITEMSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetState,, wParam:WPARAM, lParam:LPARAM
  local dNew:DWORD, dMask:DWORD

  SetObject xcx
  mov xdx, lParam
  mov eax, [xdx].LVITEM.state
  mov edx, [xdx].LVITEM.stateMask
  mov dNew, eax
  mov dMask, edx
  .if wParam == -1
    OCall xcx.SelectAll, dNew, dMask
    mov eax, TRUE
  .else
    OCall xcx.ChangeState, DWORD ptr wParam, dNew, dMask
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetTextBk
; Purpose:    Event procedure for LVM_SETTEXTBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetTextBk, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dClrTextBk, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetTextColor
; Purpose:    Event procedure for LVM_SETTEXTCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSetTextColor, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2m [xsi].dClrText, DWORD ptr lParam, eax
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSetView
; Purpose:    Event procedure for LVM_SETVIEW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = 1 or -1 if the view is not supported.

Method NeoListView.OnSetView, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax <= LV_VIEW_LIST                               ;Not LV_VIEW_TILE
    mov ecx, LVS_ICON
    .if eax == LV_VIEW_DETAILS
      mov ecx, LVS_REPORT
    .elseif eax == LV_VIEW_SMALLICON
      mov ecx, LVS_SMALLICON
    .elseif eax == LV_VIEW_LIST
      mov ecx, LVS_LIST
    .endif
    mov ebx, [xsi].dStyle
    and ebx, not LVS_TYPEMASK
    or ebx, ecx
    OCall xsi.EndEdit, TRUE
    OCall xsi.TakeStyle, ebx
    m2z [xsi].dTopRow
    m2z [xsi].sdLeft
    OCall xsi.Changed
    .if [xsi].dFocus != -1
      OCall xsi.ShowItem, [xsi].dFocus
    .endif
    mov eax, 1
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSortItems
; Purpose:    Event procedure for LVM_SORTITEMS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSortItems,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Sort, lParam, wParam, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSortItemsEx
; Purpose:    Event procedure for LVM_SORTITEMSEX message. The function gets the indexes.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoListView.OnSortItemsEx,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.Sort, lParam, wParam, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnStyleChanged
; Purpose:    Event procedure for WM_STYLECHANGED message. The view can be another one.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnStyleChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == GWL_STYLE
    mov xax, lParam
    mov eax, [xax].STYLESTRUCT.styleNew
    OCall xsi.TakeStyle, eax
    OCall xsi.Changed
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnSubHitTest
; Purpose:    Event procedure for LVM_SUBITEMHITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoListView.OnSubHitTest, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.FindPlace, [xbx].LVHITTESTINFO.pt.x, [xbx].LVHITTESTINFO.pt.y, xbx, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The time for a double click is over.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoListView.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NLV_TIMER_EDIT
    invoke KillTimer, [xsi].hWnd, NLV_TIMER_EDIT
    .if [xsi].dCtlState & NEOS_FOCUSED
      OCall xsi.BeginEdit, [xsi].dFocus
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PaintItem
; Purpose:    Paint an item. The font is already selected in the Canvas.
; Arguments:  Arg1: Index of the item.
;             Arg2: TRUE = the parent wants NM_CUSTOMDRAW for the items.
; Return:     Nothing.

Method NeoListView.PaintItem, uses xbx xdi xsi, dIndex:DWORD, dCustom:DWORD
  local Boxes:NEO_LIST_BOXES, Item:LVITEM, Draw:NMLVCUSTOMDRAW, Rct:RECT, dRowState:DWORD
  local dResult:DWORD, dSub:DWORD, dClrRow:COLORREF, dClrItem:COLORREF, dClrPaper:COLORREF
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall xsi.GetBoxes, dIndex, addr Boxes
  OCall xsi.GetDisp, dIndex, 0, LVIF_TEXT or LVIF_IMAGE or LVIF_STATE, addr Item, addr cText

  ;State
  mov ebx, Item.state
  xor edi, edi
  .if ebx & LVIS_SELECTED
    or edi, NVR_SELECTED
  .endif
  mov eax, dIndex
  inc eax
  .if (ebx & LVIS_DROPHILITED) || (eax == [xsi].dHotPart && [xsi].dPanning == FALSE && [xsi].dBand == FALSE)
    or edi, NVR_HOT
  .endif
  .if ebx & LVIS_FOCUSED
    .if !(edi & NVR_SELECTED) || !([xsi].dStyle & LVS_SINGLESEL)
      or edi, NVR_FOCUS
    .endif
  .endif
  mov dRowState, edi

  ;Colors of the parent
  mov eax, [xsi].dClrText
  .if eax == NEO_CLR_DEFAULT
    OCall xsi.GetColor, NTC_TEXT
  .endif
  mov dClrRow, eax
  mov dClrItem, eax
  m2z dResult
  mov dClrPaper, NEO_CLR_DEFAULT
  .if [xsi].dClrTextBk != NEO_CLR_DEFAULT && [xsi].dClrTextBk != CLR_NONE
    m2m dClrPaper, [xsi].dClrTextBk, eax
  .endif
  .if dCustom != FALSE
    invoke SaveDC, [xsi].Canvas.hDC
    invoke MemZero, addr Draw, sizeof(NMLVCUSTOMDRAW)
    CloneRect Draw.nmcd.rc, Boxes.Bounds, xax
    m2m Draw.nmcd.lItemlParam, Item.lParam, xax
    .if edi & NVR_SELECTED
      or Draw.nmcd.uItemState, CDIS_SELECTED
    .endif
    .if ebx & LVIS_FOCUSED
      or Draw.nmcd.uItemState, CDIS_FOCUS
    .endif
    .if edi & NVR_HOT
      or Draw.nmcd.uItemState, CDIS_HOT
    .endif
    m2m Draw.clrText, dClrRow, eax
    m2m Draw.clrTextBk, dClrPaper, eax
    OCall xsi.SendDraw, addr Draw, CDDS_ITEMPREPAINT, dIndex, 0
    mov dResult, eax
    .if eax & CDRF_SKIPDEFAULT
      invoke RestoreDC, [xsi].Canvas.hDC, -1
      ExitMethod
    .endif
    m2m dClrItem, Draw.clrText, eax
    m2m dClrPaper, Draw.clrTextBk, eax
  .endif

  ;Background
  invoke GdiFlush
  .if dClrPaper != NEO_CLR_DEFAULT && dClrPaper != CLR_NONE
    mov ebx, dClrPaper
    or ebx, 0FF000000h
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Boxes.Bounds, ebx, PXC_OP_COPY
  .endif
  OCall xsi.PaintBox, addr Boxes.Select, dRowState
  .if !(dRowState & (NVR_SELECTED or NVR_HOT)) && !([xsi].dCtlState & NEOS_DISABLED)
    mov eax, dClrItem
  .endif
  mov dClrRow, eax

  ;Check box and image
  mov ebx, Item.state
  and ebx, LVIS_STATEIMAGEMASK
  shr ebx, 12
  .if ebx != 0
    dec ebx                                             ;0 = first state image
    .if [xsi].hImgState != 0
      OCall xsi.PaintImage, [xsi].hImgState, ebx, addr Boxes.Check, ILD_TRANSPARENT
    .elseif [xsi].dExStyle & LVS_EX_CHECKBOXES
      mov eax, dRowState
      .if [xsi].dView == LV_VIEW_DETAILS && !([xsi].dExStyle & LVS_EX_FULLROWSELECT)
        and eax, not NVR_SELECTED                       ;The box is not on the selected area
      .elseif [xsi].dView != LV_VIEW_ICON && [xsi].dView != LV_VIEW_DETAILS
        and eax, not NVR_SELECTED
      .endif
      mov edi, eax
      OCall xsi.PaintCheck, addr Boxes.Check, ebx, edi
    .endif
  .endif
  mov xdi, [xsi].hImgSmall
  .if [xsi].dView == LV_VIEW_ICON
    mov xdi, [xsi].hImgNormal
  .endif
  .if xdi != 0 && Item.iImage >= 0
    mov ebx, Item.state
    and ebx, LVIS_OVERLAYMASK
    or ebx, ILD_TRANSPARENT
    .if Item.state & LVIS_CUT
      or ebx, ILD_BLEND50
    .endif
    OCall xsi.PaintImage, xdi, Item.iImage, addr Boxes.Icon, ebx
  .endif

  ;Text of the first column
  .if dResult & CDRF_NOTIFYSUBITEMDRAW
    OCall xsi.SendDraw, addr Draw, CDDS_ITEMPREPAINT or CDDS_SUBITEM, dIndex, 0
    .if !(dRowState & (NVR_SELECTED or NVR_HOT))
      m2m dClrRow, Draw.clrText, eax
    .endif
  .endif
  invoke SetTextColor, [xsi].Canvas.hDC, dClrRow
  mov edi, DT_CENTER or DT_WORDBREAK or DT_EDITCONTROL or DT_END_ELLIPSIS or DT_NOPREFIX
  .if [xsi].dView != LV_VIEW_ICON
    OCall xsi.GetFormat, 0
    mov edi, eax
    or edi, DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS or DT_NOPREFIX
  .endif
  invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Boxes.Label_, edi

  ;Other columns
  .if [xsi].dView == LV_VIEW_DETAILS
    mov dSub, 1
    .while TRUE
      mov eax, dSub
      .break .if eax >= [xsi].Header.Items.dCount
      OCall xsi.GetColumnRect, dIndex, dSub, addr Rct
      mov eax, Rct.left
      mov ecx, Rct.right
      .if SDWORD ptr eax < [xsi].View.right && SDWORD ptr ecx > [xsi].View.left && SDWORD ptr eax < ecx
        mov ebx, dClrRow
        .if dResult & CDRF_NOTIFYSUBITEMDRAW
          CloneRect Draw.nmcd.rc, Rct, xax
          m2m Draw.clrText, dClrItem, eax
          m2m Draw.clrTextBk, dClrPaper, eax
          OCall xsi.SendDraw, addr Draw, CDDS_ITEMPREPAINT or CDDS_SUBITEM, dIndex, dSub
          mov edi, eax
          .if !(dRowState & NVR_SELECTED)
            .if !(dRowState & NVR_HOT)
              mov ebx, Draw.clrText
            .endif
            mov eax, Draw.clrTextBk
            .if eax != dClrPaper && eax != CLR_NONE
              or Draw.clrTextBk, 0FF000000h
              invoke GdiFlush
              OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, Draw.clrTextBk, PXC_OP_COPY
            .endif
          .endif
        .else
          xor edi, edi
        .endif
        .if !(edi & CDRF_SKIPDEFAULT)
          invoke SetTextColor, [xsi].Canvas.hDC, ebx
          mov edi, LVIF_TEXT
          .if [xsi].dExStyle & LVS_EX_SUBITEMIMAGES
            or edi, LVIF_IMAGE
          .endif
          OCall xsi.GetDisp, dIndex, dSub, edi, addr Item, addr cText
          mov ebx, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))
          add Rct.left, ebx
          sub Rct.right, ebx
          .if (edi & LVIF_IMAGE) && Item.iImage >= 0 && [xsi].hImgSmall != 0
            CloneRect Draw.nmcd.rc, Rct, xax
            mov eax, Rct.left
            add eax, [xsi].SmallSize.x
            mov Draw.nmcd.rc.right, eax
            add eax, ebx
            mov Rct.left, eax
            OCall xsi.PaintImage, [xsi].hImgSmall, Item.iImage, addr Draw.nmcd.rc, ILD_TRANSPARENT
          .endif
          mov eax, Rct.left
          .if SDWORD ptr eax < Rct.right
            OCall xsi.GetFormat, dSub
            or eax, DT_SINGLELINE or DT_VCENTER or DT_END_ELLIPSIS or DT_NOPREFIX
            mov edi, eax
            invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Rct, edi
          .endif
        .endif
      .endif
      inc dSub
    .endw
  .endif
  .if dCustom != FALSE
    .if dResult & CDRF_NOTIFYPOSTPAINT
      OCall xsi.SendDraw, addr Draw, CDDS_ITEMPOSTPAINT, dIndex, 0
    .endif
    invoke RestoreDC, [xsi].Canvas.hDC, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PaintRows
; Purpose:    Paint the items, the grid lines and the frame of the mouse selection.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.PaintRows, uses xbx xdi xsi
  local dFirst:DWORD, dLast:DWORD, Draw:NMLVCUSTOMDRAW, dResult:DWORD, Hint:NMLVCACHEHINT, Rct:RECT
  local dClrLine:COLORREF, sdPixel:SDWORD

  SetObject xsi
  invoke MemZero, addr Draw, sizeof(NMLVCUSTOMDRAW)
  CloneRect Draw.nmcd.rc, [xsi].View, xax
  OCall xsi.SendDraw, addr Draw, CDDS_PREPAINT, 0, 0
  mov dResult, eax
  .if !(eax & CDRF_SKIPDEFAULT)
    ;Visible items
    mov edi, $32($OCall(xsi.GetPageRows))
    mov eax, [xsi].dView
    .if eax == LV_VIEW_DETAILS
      mov eax, [xsi].dTopRow
      mov dFirst, eax
      lea eax, [eax + edi + 2]
      mov dLast, eax
    .elseif eax == LV_VIEW_LIST
      mov ebx, $32($OCall(xsi.GetCellWidth))
      mov eax, [xsi].sdLeft
      xor edx, edx
      div ebx
      mul edi
      mov dFirst, eax
      mov eax, [xsi].sdLeft
      add eax, [xsi].View.right
      sub eax, [xsi].View.left
      xor edx, edx
      div ebx
      inc eax
      mul edi
      mov dLast, eax
    .else
      mov ebx, $32($OCall(xsi.GetColumns))
      mov eax, [xsi].dTopRow
      mul ebx
      mov dFirst, eax
      mov eax, [xsi].dTopRow
      add eax, edi
      add eax, 2
      mul ebx
      mov dLast, eax
    .endif
    uMin dLast, [xsi].dCount, eax
    mov dLast, eax

    mov ebx, dFirst
    .if ([xsi].dStyle & LVS_OWNERDATA) && ebx < dLast
      mov Hint.iFrom, ebx
      mov eax, dLast
      dec eax
      mov Hint.iTo, eax
      OCall xsi.SendNotify, addr Hint, LVN_ODCACHEHINT
    .endif
    .while ebx < dLast
      mov eax, dResult
      and eax, CDRF_NOTIFYITEMDRAW
      mov edx, ebx
      OCall xsi.PaintItem, edx, eax
      inc ebx
    .endw
    invoke GdiFlush

    .if [xsi].dView == LV_VIEW_DETAILS && ([xsi].dExStyle & LVS_EX_GRIDLINES)
      OCall xsi.GetColor, NTC_BORDER_DISABLED
      mov dClrLine, eax
      mov sdPixel, $32($OCall(xsi.Scale, 1))
      CloneRect Rct, [xsi].View, xax
      mov ebx, [xsi].View.top
      .while TRUE
        add ebx, [xsi].dRowHeight
        .break .if [xsi].dRowHeight == 0
        .break .if SDWORD ptr ebx > [xsi].View.bottom
        mov Rct.bottom, ebx
        mov eax, ebx
        sub eax, sdPixel
        mov Rct.top, eax
        OCall xsi.FillBox, addr Rct, 0, dClrLine
      .endw
      xor edi, edi
      .while edi < [xsi].Header.Items.dCount
        OCall xsi.GetColumnRect, 0, edi, addr Rct
        m2m Rct.top, [xsi].View.top, eax
        m2m Rct.bottom, [xsi].View.bottom, eax
        mov eax, Rct.right
        sub eax, sdPixel
        mov Rct.left, eax
        OCall xsi.FillBox, addr Rct, 0, dClrLine
        inc edi
      .endw
    .endif

    .if [xsi].dBand != FALSE
      OCall xsi.GetBand, addr Rct
      mov edi, $32($OCall(xsi.GetColor, NTC_ACCENT))
      and edi, 0FFFFFFh
      or edi, 40000000h
      OCall [xsi].Canvas::PixelCanvas.FillArea, addr Rct, edi, PXC_OP_BLEND
    .endif
    .if dResult & CDRF_NOTIFYPOSTPAINT
      CloneRect Draw.nmcd.rc, [xsi].View, xax
      OCall xsi.SendDraw, addr Draw, CDDS_POSTPAINT, 0, 0
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PartAt
; Purpose:    Return the part at a position. The free area is the part after the last item.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Index + 1, or NEO_PART_NONE outside of the rows.

Method NeoListView.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Hit:LVHITTESTINFO

  SetObject xsi
  OCall xsi.FindPlace, sdX, sdY, addr Hit, FALSE
  inc eax
  .if eax == 0 && Hit.flags == LVHT_NOWHERE
    mov eax, [xsi].dCount
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PartCancel
; Purpose:    The mouse was taken away.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.PartCancel
  SetObject xcx
  mov [xcx].dBand, FALSE
  mov [xcx].dPanning, FALSE
  mov [xcx].dPressMode, NLP_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PartDrag
; Purpose:    A finger scrolls, the mouse marks an area or drags the items.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoListView.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  local Header:NMLISTVIEW

  SetObject xsi
  OCall xsi.IsTouchInput
  .if eax != FALSE
    OCall xsi.PanMove, sdX, sdY
  .elseif [xsi].dBand != FALSE
    OCall xsi.MoveBand, sdX, sdY
  .elseif [xsi].dPressMode != NLP_DRAG && [xsi].dPressMode != NLP_CHECK
    OCall xsi.IsDragged, sdX, sdY, 4
    .if eax != FALSE
      .if [xsi].dPressMode == NLP_FREE
        .if [xsi].dCount <= NLV_BAND_MAX
          OCall xsi.MoveBand, sdX, sdY
        .endif
      .elseif [xsi].dPressItem != -1
        mov [xsi].dPressMode, NLP_DRAG
        invoke MemZero, addr Header, sizeof(NMLISTVIEW)
        m2m Header.iItem, [xsi].dPressItem, eax
        m2m Header.ptAction.x, [xsi].sdDragX, eax
        m2m Header.ptAction.y, [xsi].sdDragY, eax
        OCall xsi.SendNotify, addr Header, LVN_BEGINDRAG
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PartPress
; Purpose:    A mouse button or finger was pressed. A finger selects when it is lifted.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoListView.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Hit:LVHITTESTINFO

  SetObject xsi
  OCall xsi.PanStart, sdX, sdY
  invoke KillTimer, [xsi].hWnd, NLV_TIMER_EDIT
  OCall xsi.FindPlace, sdX, sdY, addr Hit, FALSE
  mov [xsi].dPressItem, eax
  mov [xsi].dPressMode, NLP_NONE
  m2m [xsi].dPressFlags, Hit.flags, eax
  OCall xsi.IsTouchInput
  .if eax == FALSE
    OCall xsi.PressItem
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PartRelease
; Purpose:    The mouse button or finger was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if it is still on the part.
; Return:     Nothing.

Method NeoListView.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  local hView:HWND, sdX:SDWORD, sdY:SDWORD, dMode:DWORD

  SetObject xsi
  m2m hView, [xsi].hWnd, xax
  m2m sdX, [xsi].sdDragX, eax
  m2m sdY, [xsi].sdDragY, eax
  .if [xsi].dPanning != FALSE || [xsi].dBand != FALSE
    mov [xsi].dPanning, FALSE
    mov [xsi].dBand, FALSE
    OCall xsi.Invalidate
  .elseif dInside != FALSE && [xsi].dPressMode != NLP_DRAG
    OCall xsi.IsTouchInput
    .if eax != FALSE
      OCall xsi.PressItem
    .endif
    m2m dMode, [xsi].dPressMode, eax
    mov ebx, [xsi].dPressItem
    .if dMode == NLP_LATER
      OCall xsi.SelectOnly, ebx
    .endif
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      invoke KillTimer, hView, NLV_TIMER_EDIT
      OCall xsi.Activate, NM_DBLCLK, ebx, sdX, sdY
      invoke IsWindow, hView
      .if eax != FALSE && ebx != -1 && dMode != NLP_CHECK && !([xsi].dExStyle & LVS_EX_ONECLICKACTIVATE)
        OCall xsi.Activate, LVN_ITEMACTIVATE, ebx, sdX, sdY ;Last call, it can destroy the object
      .endif
    .else
      .if dMode == NLP_EDIT && ([xsi].dStyle & LVS_EDITLABELS)
        invoke GetDoubleClickTime
        invoke SetTimer, hView, NLV_TIMER_EDIT, eax, NULL
      .endif
      OCall xsi.Activate, NM_CLICK, ebx, sdX, sdY
      invoke IsWindow, hView
      .if eax != FALSE && ebx != -1 && dMode != NLP_CHECK && ([xsi].dExStyle & LVS_EX_ONECLICKACTIVATE)
        OCall xsi.Activate, LVN_ITEMACTIVATE, ebx, sdX, sdY ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PressItem
; Purpose:    Select the item of the last PartPress, depending on Shift and Ctrl.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.PressItem, uses xbx xdi xsi
  SetObject xsi
  mov ebx, [xsi].dPressItem
  mov edi, $32($OCall(xsi.GetModifiers))
  .if ebx == -1
    mov [xsi].dBandKeep, edi
    .if edi == 0
      OCall xsi.ClearSelection, -1
    .endif
    .if !([xsi].dStyle & LVS_SINGLESEL)
      mov [xsi].dPressMode, NLP_FREE                    ;The mouse can mark an area
    .endif
  .elseif [xsi].dPressFlags == LVHT_ONITEMSTATEICON && ([xsi].dExStyle & LVS_EX_CHECKBOXES)
    mov [xsi].dPressMode, NLP_CHECK
    OCall xsi.ToggleCheck, ebx
  .elseif ([xsi].dStyle & LVS_SINGLESEL) || edi == 0
    OCall xsi.GetState, ebx
    .if (eax & LVIS_SELECTED) && [xsi].dSelCount > 1
      ;The others are deselected later, perhaps all of them are dragged now
      mov [xsi].dPressMode, NLP_LATER
      mov [xsi].dMark, ebx
      OCall xsi.ChangeState, ebx, LVIS_FOCUSED, LVIS_FOCUSED
      OCall xsi.TellFocus
    .else
      .if (eax & LVIS_SELECTED) && ebx == [xsi].dFocus && [xsi].dHadFocus != 0 && \
          [xsi].dPressFlags == LVHT_ONITEMLABEL
        mov [xsi].dPressMode, NLP_EDIT                  ;Second slow click
      .endif
      OCall xsi.SelectOnly, ebx
    .endif
  .elseif edi & NVK_SHIFT
    and edi, NVK_CONTROL
    OCall xsi.SelectRange, ebx, edi
  .else
    mov [xsi].dMark, ebx
    OCall xsi.GetState, ebx
    and eax, LVIS_SELECTED
    xor eax, LVIS_SELECTED or LVIS_FOCUSED
    mov edi, eax
    OCall xsi.ChangeState, ebx, edi, LVIS_SELECTED or LVIS_FOCUSED
    OCall xsi.TellFocus
  .endif
  OCall xsi.Invalidate
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.PutState
; Purpose:    Store the state of an item.
; Arguments:  Arg1: Index of the item.
;             Arg2: LVIS_xxx.
; Return:     Nothing.

Method NeoListView.PutState, uses xbx xsi, dIndex:DWORD, dNewState:DWORD
  SetObject xsi
  mov ebx, dNewState
  .if [xsi].dStyle & LVS_OWNERDATA
    mov xcx, [xsi].pSelBits
    .if xcx != NULL
      mov eax, dIndex
      mov edx, eax
      shr edx, 5
      and eax, 31
      .if ebx & LVIS_SELECTED
        bts DWORD ptr [xcx + sizeof(DWORD)*xdx], eax
      .else
        btr DWORD ptr [xcx + sizeof(DWORD)*xdx], eax
      .endif
    .endif
  .else
    OCall xsi.GetItem, dIndex
    .if xax != NULL
      and ebx, not LVIS_FOCUSED
      mov [xax].NEO_LIST_ROW.dState, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.Scrolled
; Purpose:    Place the header above the rows.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.Scrolled, uses xbx xdi xsi
  local sdTop:SDWORD

  SetObject xsi
  .if [xsi].Header.hWnd != 0
    OCall xsi.GetHeadHeight
    .if eax != 0
      mov ebx, eax
      mov eax, [xsi].View.top
      sub eax, ebx
      mov sdTop, eax
      mov edi, [xsi].View.right
      sub edi, [xsi].View.left
      OCall [xsi].Header::NeoHeader.SetOffset, [xsi].sdLeft
      invoke SetWindowPos, [xsi].Header.hWnd, NULL, [xsi].View.left, sdTop, edi, ebx, \
                           SWP_NOZORDER or SWP_NOACTIVATE or SWP_SHOWWINDOW
    .else
      invoke ShowWindow, [xsi].Header.hWnd, SW_HIDE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SearchText
; Purpose:    Select the next item that starts with a text.
; Arguments:  Arg1: -> Text.
;             Arg2: TRUE = start after the selected item, FALSE = with it.
; Return:     Nothing.

Method NeoListView.SearchText, uses xbx xsi, pText:PSTRING, dNext:DWORD
  local Info:LVFINDINFO

  SetObject xsi
  invoke MemZero, addr Info, sizeof(LVFINDINFO)
  mov Info.flags, LVFI_STRING or LVFI_PARTIAL or LVFI_WRAP
  m2m Info.psz, pText, xax
  mov ebx, [xsi].dFocus
  .if ebx != -1 && dNext == FALSE
    dec ebx
  .endif
  OCall xsi.Find, ebx, addr Info
  .if eax < [xsi].dCount
    mov ebx, eax
    OCall xsi.MoveFocus, ebx, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SelectAll
; Purpose:    Change the state of all items.
; Arguments:  Arg1: LVIS_xxx, new values.
;             Arg2: LVIS_xxx, bits to change.
; Return:     Nothing.

Method NeoListView.SelectAll, uses xbx xsi, dNewState:DWORD, dMask:DWORD
  local Header:NMLISTVIEW

  SetObject xsi
  .if ([xsi].dStyle & LVS_OWNERDATA) && dMask == LVIS_SELECTED && [xsi].pSelBits != NULL
    ;One notification for all items, as in Windows
    invoke MemZero, addr Header, sizeof(NMLISTVIEW)
    mov Header.iItem, -1
    mov Header.uChanged, LVIF_STATE
    mov ebx, [xsi].dCount
    add ebx, 31
    shr ebx, 5
    shl ebx, 2
    .if dNewState & LVIS_SELECTED
      mov Header.uNewState, LVIS_SELECTED
      m2m [xsi].dSelCount, [xsi].dCount, eax
      invoke MemFillB, [xsi].pSelBits, ebx, 0FFh
    .else
      mov Header.uOldState, LVIS_SELECTED
      m2z [xsi].dSelCount
      invoke MemZero, [xsi].pSelBits, ebx
    .endif
    OCall xsi.Invalidate
    OCall xsi.SendNotify, addr Header, LVN_ITEMCHANGED
  .else
    xor ebx, ebx
    .while ebx < [xsi].dCount
      OCall xsi.ChangeState, ebx, dNewState, dMask
      inc ebx
    .endw
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SelectOnly
; Purpose:    Select an item and deselect the others.
; Arguments:  Arg1: Index of the item.
; Return:     Nothing.

Method NeoListView.SelectOnly, uses xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.ClearSelection, dIndex
  m2m [xsi].dMark, dIndex, eax
  OCall xsi.ChangeState, dIndex, LVIS_SELECTED or LVIS_FOCUSED, LVIS_SELECTED or LVIS_FOCUSED
  OCall xsi.TellFocus
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SelectRange
; Purpose:    Select the items from the selection mark to an item.
; Arguments:  Arg1: Index of the item.
;             Arg2: TRUE = keep the other selected items.
; Return:     Nothing.

Method NeoListView.SelectRange, uses xbx xdi xsi, dIndex:DWORD, dKeep:DWORD
  SetObject xsi
  mov ebx, [xsi].dMark
  .if ebx >= [xsi].dCount
    mov ebx, [xsi].dFocus
    .if ebx >= [xsi].dCount
      xor ebx, ebx
    .endif
    mov [xsi].dMark, ebx
  .endif
  uMax ebx, dIndex, edi
  uMin ebx, dIndex, ebx
  .if dKeep == FALSE && [xsi].dSelCount != 0
    OCall xsi.ClearOutside, ebx, edi
  .endif
  .while ebx <= edi
    OCall xsi.ChangeState, ebx, LVIS_SELECTED, LVIS_SELECTED
    inc ebx
  .endw
  OCall xsi.ChangeState, dIndex, LVIS_FOCUSED, LVIS_FOCUSED
  OCall xsi.TellFocus
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SendDraw
; Purpose:    Send NM_CUSTOMDRAW to the parent.
; Arguments:  Arg1: -> NMLVCUSTOMDRAW.
;             Arg2: CDDS_xxx.
;             Arg3: Index of the item.
;             Arg4: Column.
; Return:     eax = CDRF_xxx.

Method NeoListView.SendDraw,, pDraw:POINTER, dStage:DWORD, dIndex:DWORD, dSub:DWORD
  SetObject xcx
  mov xdx, pDraw
  m2m [xdx].NMLVCUSTOMDRAW.nmcd.hdc, [xcx].Canvas.hDC, xax
  m2m [xdx].NMLVCUSTOMDRAW.nmcd.dwDrawStage, dStage, eax
  mov eax, dIndex
  mov [xdx].NMLVCUSTOMDRAW.nmcd.dwItemSpec, xax
  m2m [xdx].NMLVCUSTOMDRAW.iSubItem, dSub, eax
  OCall xcx.SendNotify, pDraw, NM_CUSTOMDRAW
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SetCellText
; Purpose:    Set the text of a cell.
; Arguments:  Arg1: Index of the item.
;             Arg2: Column.
;             Arg3: -> Text, NULL or LPSTR_TEXTCALLBACK.
; Return:     eax = TRUE if succeeded.

Method NeoListView.SetCellText, uses xbx xsi, dIndex:DWORD, dSub:DWORD, pText:PSTRING
  SetObject xsi
  OCall xsi.GetCell, dIndex, dSub, TRUE
  .if xax != NULL
    mov xbx, xax
    .if [xbx].NEO_LIST_CELL.pText != LPSTR_TEXTCALLBACK
      invoke StrDispose, [xbx].NEO_LIST_CELL.pText
    .endif
    mov xax, pText
    .if xax != LPSTR_TEXTCALLBACK && xax != NULL
      invoke StrNew, xax
    .endif
    mov [xbx].NEO_LIST_CELL.pText, xax
    .if dSub == 0
      m2z [xsi].sdAutoWidth                             ;Measure again
    .endif
    OCall xsi.Invalidate
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.SetColumnWidth
; Purpose:    Change the width of a column. In the other views it is the width of the cells.
; Arguments:  Arg1: Column.
;             Arg2: Width in pixels or LVSCW_xxx.
; Return:     eax = TRUE if succeeded.

Method NeoListView.SetColumnWidth, uses xsi, dSub:DWORD, sdNewWidth:SDWORD
  SetObject xsi
  .if [xsi].dView == LV_VIEW_DETAILS
    mov eax, sdNewWidth
    .if eax == LVSCW_AUTOSIZE
      OCall xsi.FitColumn, dSub, FALSE
    .elseif eax == LVSCW_AUTOSIZE_USEHEADER
      OCall xsi.FitColumn, dSub, TRUE
    .else
      OCall [xsi].Header::NeoHeader.SetWidth, dSub, sdNewWidth
    .endif
  .else
    sMax sdNewWidth, 0, eax                             ;LVSCW_xxx = automatic
    mov [xsi].sdUserWidth, eax
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.ShiftCells
; Purpose:    Move the cells of all items after a column was inserted or deleted.
; Arguments:  Arg1: Column.
;             Arg2: 1 = inserted, -1 = deleted.
; Return:     Nothing.

Method NeoListView.ShiftCells, uses xbx xdi xsi, dColumn:DWORD, sdStep:SDWORD
  local dIndex:DWORD, pRow:POINTER, Cell:NEO_LIST_CELL

  SetObject xsi
  m2z dIndex
  .while TRUE
    OCall xsi.GetItem, dIndex
    .break .if xax == NULL
    mov pRow, xax
    mov ecx, [xax].NEO_LIST_ROW.dCells
    .if ecx > dColumn
      .if sdStep < 0
        OCall xsi.FreeCells, pRow, dColumn, 1
        ;The freed cell goes to the end
        mov xax, pRow
        mov edi, dColumn
        inc edi
        .while edi < [xax].NEO_LIST_ROW.dCells
          mov ebx, edi
          shl ebx, $Log2(sizeof(NEO_LIST_CELL))
          add xbx, [xax].NEO_LIST_ROW.pCells
          invoke MemSwap, xbx, addr [xbx - sizeof(NEO_LIST_CELL)], sizeof(NEO_LIST_CELL)
          mov xax, pRow
          inc edi
        .endw
      .else
        mov edi, ecx
        OCall xsi.GetCell, dIndex, edi, TRUE            ;One more, empty
        mov xax, pRow
        mov edi, [xax].NEO_LIST_ROW.dCells
        dec edi
        .while edi > dColumn
          mov ebx, edi
          shl ebx, $Log2(sizeof(NEO_LIST_CELL))
          add xbx, [xax].NEO_LIST_ROW.pCells
          invoke MemSwap, xbx, addr [xbx - sizeof(NEO_LIST_CELL)], sizeof(NEO_LIST_CELL)
          mov xax, pRow
          dec edi
        .endw
      .endif
    .endif
    inc dIndex
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.ShowItem
; Purpose:    Scroll until an item is visible.
; Arguments:  Arg1: Index of the item.
; Return:     Nothing.

Method NeoListView.ShowItem, uses xbx xdi xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].dCount
    OCall xsi.Update
    mov ebx, dIndex
    .if [xsi].dView == LV_VIEW_LIST
      mov edi, $32($OCall(xsi.GetPageRows))
      mov eax, ebx
      xor edx, edx
      div edi
      mov ebx, eax
      mov edi, $32($OCall(xsi.GetCellWidth))
      imul ebx, edi                                     ;Position of the column
      add edi, ebx
      sub edi, [xsi].View.right
      add edi, [xsi].View.left                          ;Its right side is visible
      .if SDWORD ptr ebx < [xsi].sdLeft
        OCall xsi.SetLeft, ebx
      .elseif SDWORD ptr edi > [xsi].sdLeft
        sMin edi, ebx, edi
        OCall xsi.SetLeft, edi
      .endif
    .else
      .if [xsi].dView != LV_VIEW_DETAILS
        mov edi, $32($OCall(xsi.GetColumns))
        mov eax, ebx
        xor edx, edx
        div edi
        mov ebx, eax
      .endif
      OCall xsi.ShowRow, ebx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.Sort
; Purpose:    Sort the items with a function of the application.
; Arguments:  Arg1: -> Function.
;             Arg2: Value for the function.
;             Arg3: TRUE = the function gets indexes, FALSE = the values of the items.
; Return:     eax = TRUE if succeeded.

Method NeoListView.Sort, uses xbx xdi xsi, pProc:POINTER, xValue:LPARAM, dByIndex:DWORD
  SetObject xsi
  xor eax, eax
  .if !([xsi].dStyle & LVS_OWNERDATA)
    OCall xsi.EndEdit, FALSE
    m2m [xsi].pSortProc, pProc, xax
    m2m [xsi].xSortParam, xValue, xax
    m2m [xsi].dSortIndex, dByIndex, eax
    ;The collection keeps its order while the items are compared
    mov eax, [xsi].Items.dCount
    .if eax > 1
      mov ebx, eax
      shl eax, $Log2(sizeof(POINTER))
      mov dByIndex, eax
      MemAlloc eax
      .if xax == NULL
        ExitMethod
      .endif
      mov xdi, xax
      invoke MemClone, xdi, [xsi].Items.pItems, dByIndex
      xor ecx, ecx
      .while ecx < ebx
        mov xax, [xdi + sizeof(POINTER)*xcx]
        mov [xax].NEO_LIST_ROW.dIndex, ecx
        inc ecx
      .endw
      DCall NULL::NeoScrollView.SortItems, xdi, ebx, $MethodAddr(NeoListView.CompareItems), xsi
      invoke MemClone, [xsi].Items.pItems, xdi, dByIndex
      MemFree xdi
      ;The same item keeps the focus
      mov xdi, [xsi].Items.pItems
      mov edx, [xsi].dFocus
      xor ecx, ecx
      .while ecx < ebx
        mov xax, [xdi + sizeof(POINTER)*xcx]
        .if edx == [xax].NEO_LIST_ROW.dIndex
          mov [xsi].dFocus, ecx
          .break
        .endif
        inc ecx
      .endw
      m2m [xsi].dMark, [xsi].dFocus, eax
    .endif
    OCall xsi.Changed
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.TakeColumn
; Purpose:    Convert a LVCOLUMN to a HDITEM.
; Arguments:  Arg1: -> LVCOLUMN.
;             Arg2: -> HDITEM.
; Return:     Nothing.

Method NeoListView.TakeColumn, uses xbx xdi, pColumn:POINTER, pItem:POINTER
  invoke MemZero, pItem, sizeof(HDITEM)
  mov xbx, pColumn
  mov xdi, pItem
  assume xbx:ptr LVCOLUMN, xdi:ptr HDITEM
  .if [xbx].mask_ & LVCF_FMT
    or [xdi].mask_, HDI_FORMAT
    mov eax, [xbx].fmt                                  ;The bits are the same ones
    and eax, not (LVCFMT_COL_HAS_IMAGES or HDF_SORTUP or HDF_SORTDOWN or HDF_CHECKBOX or HDF_CHECKED)
    or eax, HDF_STRING
    mov [xdi].fmt, eax
  .endif
  .if [xbx].mask_ & LVCF_WIDTH
    or [xdi].mask_, HDI_WIDTH
    m2m [xdi].cxy, [xbx].cx_, eax
  .endif
  .if [xbx].mask_ & LVCF_TEXT
    or [xdi].mask_, HDI_TEXT
    m2m [xdi].pszText, [xbx].pszText, xax
  .endif
  .if [xbx].mask_ & LVCF_IMAGE
    or [xdi].mask_, HDI_IMAGE
    m2m [xdi].iImage, [xbx].iImage, eax
  .endif
  .if [xbx].mask_ & LVCF_ORDER
    or [xdi].mask_, HDI_ORDER
    m2m [xdi].iOrder, [xbx].iOrder, eax
  .endif
  assume xbx:NOTHING, xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.TakeStyle
; Purpose:    Use the bits of a window style.
; Arguments:  Arg1: Style.
; Return:     Nothing.

Method NeoListView.TakeStyle,, dNewStyle:DWORD
  SetObject xcx
  mov eax, dNewStyle
  mov [xcx].dStyle, eax
  and eax, LVS_TYPEMASK
  .if eax == LVS_REPORT
    mov eax, LV_VIEW_DETAILS
  .elseif eax == LVS_SMALLICON
    mov eax, LV_VIEW_SMALLICON
  .elseif eax == LVS_LIST
    mov eax, LV_VIEW_LIST
  .else
    mov eax, LV_VIEW_ICON
  .endif
  mov [xcx].dView, eax
  mov [xcx].dNoBars, 0
  .if [xcx].dStyle & LVS_NOSCROLL
    mov [xcx].dNoBars, NVB_NOVERT or NVB_NOHORZ
  .endif
  mov [xcx].dWheelRows, 3
  .if eax == LV_VIEW_ICON
    mov [xcx].dWheelRows, 1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.TellFocus
; Purpose:    Tell screen readers which item has the focus now.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.TellFocus, uses xbx xsi
  SetObject xsi
  mov ebx, [xsi].dFocus
  .if ebx < [xsi].dCount
    invoke NotifyWinEvent, EVENT_OBJECT_SELECTION, [xsi].hWnd, OBJID_CLIENT, 0
    inc ebx                                             ;Part
    mov eax, [xsi].dCtlState
    and eax, NEOS_FOCUSED
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.ToggleCheck
; Purpose:    Change the check box of an item. All selected items get the same state.
; Arguments:  Arg1: Index of the item.
; Return:     Nothing.

Method NeoListView.ToggleCheck, uses xbx xdi xsi, dIndex:DWORD
  SetObject xsi
  OCall xsi.GetState, dIndex
  mov edi, 2000h                                        ;State image 2 = checked
  .if eax & 2000h
    mov edi, 1000h
  .endif
  .if (eax & LVIS_SELECTED) && [xsi].dSelCount > 1
    xor ebx, ebx
    .while ebx < [xsi].dCount
      OCall xsi.GetState, ebx
      .if eax & LVIS_SELECTED
        OCall xsi.ChangeState, ebx, edi, LVIS_STATEIMAGEMASK
      .endif
      inc ebx
    .endw
  .else
    OCall xsi.ChangeState, dIndex, edi, LVIS_STATEIMAGEMASK
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoListView.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoListViewClass, $MethodAddr(NeoListView.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoListView.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoListView.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoListViewID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
