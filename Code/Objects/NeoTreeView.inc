; ==================================================================================================
; Title:      NeoTreeView.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm support of NeoTreeView objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Messages with a HTREEITEM that does not exist any more are refused.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoTreeViewClass, "OAC_NeoTreeView"
else
  externdef szNeoTreeViewClass:CHR                          ;Defined in the object library
endif

DEF_NEOTREEVIEW       textequ <DEF_NEOCONTROL>

NEO_TREE_SIGNATURE    equ   "NTRI"

NEO_TREE_ITEM struct                                    ;A HTREEITEM is a pointer to this structure
  ;-> NEO_TREE_ITEM, the root of the tree is one too
  pParent     POINTER   ?
  pFirst      POINTER   ?                               ;First child
  pLast       POINTER   ?                               ;Last child
  pNext       POINTER   ?                               ;Next one with the same parent
  pPrev       POINTER   ?
  pText       PSTRING   ?                               ;NULL or LPSTR_TEXTCALLBACK are possible
  lParam      LPARAM    ?                               ;Value of the application
  dState      DWORD     ?                               ;TVIS_xxx
  sdImage     SDWORD    ?
  sdSelImage  SDWORD    ?                               ;Selected
  sdExpImage  SDWORD    ?                               ;Expanded
  sdChildren  SDWORD    ?                               ;0, 1, I_CHILDRENCALLBACK or I_CHILDRENAUTO
  dLevel      DWORD     ?                               ;0 = below the root of the tree
  dRow        DWORD     ?                               ;See NeoTreeView.GetRow
  sdWidth     SDWORD    ?                               ;Measured width of the text
  dStamp      DWORD     ?                               ;sdWidth belongs to this font
  dSignature  DWORD     ?                               ;NEO_TREE_SIGNATURE or 0 = deleted
NEO_TREE_ITEM ends
PNEO_TREE_ITEM typedef ptr NEO_TREE_ITEM

NEO_TREE_BOXES struct                                   ;Areas of an item, client coordinates
  Row         RECT      {}                              ;Whole row
  Button      RECT      {}                              ;Empty if there is no button
  Check       RECT      {}                              ;Empty if there is no check box
  Icon        RECT      {}                              ;Empty if there is no image list
  Text        RECT      {}
  Select      RECT      {}                              ;Selected area
NEO_TREE_BOXES ends
PNEO_TREE_BOXES typedef ptr NEO_TREE_BOXES

; --------------------------------------------------------------------------------------------------
; Object:     NeoTreeView
; Purpose:    Implement a tree with branches that can be opened and closed.
; Notes:      - Messages, notifications and styles like the tree view of Windows, SysTreeView32: TVM_xxx, TVN_xxx,
;               TVITEM, TVINSERTSTRUCT. Texts in the string type of the program only.
;             - The items are linked blocks of memory, a HTREEITEM is the address of a NEO_TREE_ITEM.
;             - Rows has the items of the open branches, it is built again after a change.
;             - TVS_CHECKBOXES, HASBUTTONS, HASLINES, LINESATROOT, FULLROWSELECT, SINGLEEXPAND, EDITLABELS (it
;               needs NeoEdit in the program), NOSCROLL, NOHSCROLL.
;             - NM_CUSTOMDRAW: colors and own painting of the items.
;             - Not supported: several selected items, check boxes with 3 states, tooltips of the items,
;               TVM_CREATEDRAGIMAGE.
;             - Without the focus the selected item stays visible in gray, with and without TVS_SHOWSELALWAYS.
;             - Part n of the control is row n - 1.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoTreeView", TVS_HASBUTTONS | TVS_LINESATROOT, x, y, w, h

Object NeoTreeView, NeoTreeViewID, NeoScrollView
  RedefineMethod    Done
  VirtualMethod     Link,             PNEO_TREE_ITEM, PNEO_TREE_ITEM, PNEO_TREE_ITEM
  VirtualMethod     Unlink,           PNEO_TREE_ITEM
  VirtualMethod     FreeItems,        PNEO_TREE_ITEM, DWORD
  VirtualMethod     FreeItem,         PNEO_TREE_ITEM, DWORD
  VirtualMethod     GetItem,          LPARAM
  VirtualMethod     GetNext,          PNEO_TREE_ITEM, DWORD
  VirtualMethod     IsBelow,          PNEO_TREE_ITEM, PNEO_TREE_ITEM
  VirtualMethod     GetRow,           PNEO_TREE_ITEM
  VirtualMethod     ItemAtRow,        DWORD
  VirtualMethod     HasChildren,      PNEO_TREE_ITEM
  VirtualMethod     GetText,          PNEO_TREE_ITEM, PSTRING
  VirtualMethod     GetImage,         PNEO_TREE_ITEM
  VirtualMethod     NotifyItem,       DWORD, DWORD, PNEO_TREE_ITEM, PNEO_TREE_ITEM
  VirtualMethod     SetState,         PNEO_TREE_ITEM, DWORD, DWORD
  VirtualMethod     ToggleCheck,      PNEO_TREE_ITEM
  VirtualMethod     Expand,           PNEO_TREE_ITEM, DWORD, DWORD
  VirtualMethod     Select,           PNEO_TREE_ITEM, DWORD
  VirtualMethod     SelectUser,       PNEO_TREE_ITEM, DWORD
  VirtualMethod     ShowItem,         PNEO_TREE_ITEM
  VirtualMethod     DeleteItem,       PNEO_TREE_ITEM
  VirtualMethod     BuildRows
  VirtualMethod     GetIndent
  VirtualMethod     GetPlace,         PNEO_TREE_ITEM
  VirtualMethod     GetCheckWidth,    PNEO_TREE_ITEM
  VirtualMethod     GetBoxes,         PNEO_TREE_ITEM, PNEO_TREE_BOXES
  VirtualMethod     FindPlace,        SDWORD, SDWORD, PDWORD
  RedefineMethod    Layout
  RedefineMethod    Scrolled
  RedefineMethod    GetRowCount
  RedefineMethod    GetExtent
  RedefineMethod    GetRowHeight
  VirtualMethod     GetBoldFont
  VirtualMethod     NewFont
  VirtualMethod     SendDraw,         POINTER, DWORD, PNEO_TREE_ITEM
  VirtualMethod     PaintLines,       PNEO_TREE_ITEM, PRECT
  VirtualMethod     PaintItem,        PNEO_TREE_ITEM, DWORD
  VirtualMethod     PaintButton,      PNEO_TREE_ITEM, PNEO_TREE_BOXES, COLORREF
  RedefineMethod    PaintRows
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    OnLButtonDown,    WPARAM, LPARAM
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  VirtualMethod     PressItem
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    SearchText,       PSTRING, DWORD
  VirtualMethod     FillInfo,         PNEO_TREE_ITEM, POINTER
  VirtualMethod     BeginEdit,        PNEO_TREE_ITEM
  RedefineMethod    EditDone,         PSTRING
  VirtualMethod     SetItemText,      PNEO_TREE_ITEM, PSTRING
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  VirtualMethod     TakeStyle,        DWORD
  RedefineMethod    OnDestroy,        WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  RedefineMethod    OnSetFont,        WPARAM, LPARAM
  RedefineMethod    OnSetFocus,       WPARAM, LPARAM
  RedefineMethod    OnKillFocus,      WPARAM, LPARAM
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  StaticMethod      CheckItem,        LPARAM
  StaticMethod      CompareText,      POINTER, POINTER
  StaticMethod      CompareItems,     POINTER, POINTER
  VirtualMethod     SortChildren,     PNEO_TREE_ITEM, POINTER, POINTER
  VirtualMethod     PutItem,          PNEO_TREE_ITEM, POINTER
  VirtualMethod     IsTextBefore,     PSTRING, PNEO_TREE_ITEM
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnRButtonDown,  WM_RBUTTONDOWN
  VirtualEvent      OnRButtonUp,    WM_RBUTTONUP
  VirtualEvent      OnKeyDown,      WM_KEYDOWN
  VirtualEvent      OnTimer,        WM_TIMER
  VirtualEvent      OnStyleChanged, WM_STYLECHANGED
  VirtualEvent      OnInsertItem,   TVM_INSERTITEM
  VirtualEvent      OnDeleteItem,   TVM_DELETEITEM
  VirtualEvent      OnExpand,       TVM_EXPAND
  VirtualEvent      OnGetItem,      TVM_GETITEM
  VirtualEvent      OnSetItem,      TVM_SETITEM
  VirtualEvent      OnGetState,     TVM_GETITEMSTATE
  VirtualEvent      OnGetCount,     TVM_GETCOUNT
  VirtualEvent      OnGetEdit,      TVM_GETEDITCONTROL
  VirtualEvent      OnGetSelCount,  TVM_GETSELECTEDCOUNT
  VirtualEvent      OnGetNextItem,  TVM_GETNEXTITEM
  VirtualEvent      OnSelectItem,   TVM_SELECTITEM
  VirtualEvent      OnEnsure,       TVM_ENSUREVISIBLE
  VirtualEvent      OnGetItemRect,  TVM_GETITEMRECT
  VirtualEvent      OnGetPartRect,  TVM_GETITEMPARTRECT
  VirtualEvent      OnHitTest,      TVM_HITTEST
  VirtualEvent      OnGetIndent,    TVM_GETINDENT
  VirtualEvent      OnSetIndent,    TVM_SETINDENT
  VirtualEvent      OnGetHeight,    TVM_GETITEMHEIGHT
  VirtualEvent      OnSetHeight,    TVM_SETITEMHEIGHT
  VirtualEvent      OnGetVisCount,  TVM_GETVISIBLECOUNT
  VirtualEvent      OnGetImageList, TVM_GETIMAGELIST
  VirtualEvent      OnSetImageList, TVM_SETIMAGELIST
  VirtualEvent      OnGetBkColor,   TVM_GETBKCOLOR
  VirtualEvent      OnSetBkColor,   TVM_SETBKCOLOR
  VirtualEvent      OnGetTextColor, TVM_GETTEXTCOLOR
  VirtualEvent      OnSetTextColor, TVM_SETTEXTCOLOR
  VirtualEvent      OnGetLineColor, TVM_GETLINECOLOR
  VirtualEvent      OnSetLineColor, TVM_SETLINECOLOR
  VirtualEvent      OnGetMarkColor, TVM_GETINSERTMARKCOLOR
  VirtualEvent      OnSetMarkColor, TVM_SETINSERTMARKCOLOR
  VirtualEvent      OnSortChildren, TVM_SORTCHILDREN
  VirtualEvent      OnSortCallback, TVM_SORTCHILDRENCB
  VirtualEvent      OnEditLabel,    TVM_EDITLABEL
  VirtualEvent      OnEndEditNow,   TVM_ENDEDITLABELNOW
  VirtualEvent      OnSetMark,      TVM_SETINSERTMARK
  VirtualEvent      OnGetExStyle,   TVM_GETEXTENDEDSTYLE
  VirtualEvent      OnSetExStyle,   TVM_SETEXTENDEDSTYLE
  VirtualEvent      OnGetSearch,    TVM_GETISEARCHSTRING

  Embed             Rows,           Collection          ;Visible items, not owned
  DefineVariable    Root,           NEO_TREE_ITEM,{}      ;Parent of the first level
  DefineVariable    dCount,         DWORD,      0       ;Number of items
  DefineVariable    dExStyle,       DWORD,      0       ;TVS_EX_xxx
  DefineVariable    pSelected,      POINTER,    NULL    ;-> NEO_TREE_ITEM
  DefineVariable    pDrop,          POINTER,    NULL    ;TVGN_DROPHILITE
  DefineVariable    pFirstFree,     POINTER,    NULL    ;Deleted items, linked with pNext
  DefineVariable    pLastFree,      POINTER,    NULL
  DefineVariable    pTopItem,       POINTER,    NULL    ;First visible item
  DefineVariable    pMark,          POINTER,    NULL    ;TVM_SETINSERTMARK
  DefineVariable    dMarkAfter,     DWORD,      FALSE
  DefineVariable    hImgNormal,     HIMAGELIST, 0
  DefineVariable    hImgState,      HIMAGELIST, 0
  DefineVariable    NormalSize,     POINT,      {}
  DefineVariable    StateSize,      POINT,      {}
  DefineVariable    hBoldFont,      HFONT,      0       ;Created when it is needed
  DefineVariable    sdIndent,       SDWORD,     0       ;0 = standard
  DefineVariable    sdUserHeight,   SDWORD,     0       ;0 = standard
  DefineVariable    sdExtent,       SDWORD,     0       ;Width of the widest row
  DefineVariable    dStamp,         DWORD,      1       ;Changes with the font
  DefineVariable    dClrText,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dClrLine,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    dClrMark,       COLORREF,   NEO_CLR_DEFAULT
  DefineVariable    pEditItem,      POINTER,    NULL
  DefineVariable    pPressItem,     POINTER,    NULL    ;Item below the pressed mouse
  DefineVariable    dPressFlags,    DWORD,      0       ;TVHT_xxx
  DefineVariable    dPressMode,     DWORD,      0       ;NTP_xxx
  DefineVariable    dHadFocus,      DWORD,      0       ;Focus before the click

  RedefineVariable  pClassName,     offset szNeoTreeViewClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NTV_INDENT            equ   20                          ;Space for each level
NTV_LINE_START        equ   4                           ;Position of the first line
NTV_EDIT_MORE         equ   40                          ;The text control is wider than the text
NTV_TIMER_EDIT        equ   1

;What the pressed mouse does (NeoTreeView.dPressMode)
NTP_NONE              equ   0
NTP_BUTTON            equ   1                           ;Button or check box
NTP_EDIT              equ   2                           ;Edit the text if there is no double click
NTP_DRAG              equ   3                           ;TVN_BEGINDRAG was sent

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.BeginEdit
; Purpose:    Let the user change the text of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     xax = Window HANDLE of the text control or 0.

Method NeoTreeView.BeginEdit, uses xbx xsi, pItem:PNEO_TREE_ITEM
  local Info:NMTVDISPINFO, Boxes:NEO_TREE_BOXES, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pItem
  xor eax, eax
  .if xbx != NULL
    OCall xsi.EndEdit, FALSE
    OCall xsi.ShowItem, xbx
    OCall xsi.GetText, xbx, addr cText
    OCall xsi.FillInfo, xbx, addr Info
    lea xax, cText
    mov Info.item.pszText, xax
    OCall xsi.SendNotify, addr Info, TVN_BEGINLABELEDIT
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov [xsi].pEditItem, xbx
    OCall xsi.GetBoxes, xbx, addr Boxes
    OCall xsi.Scale, NTV_EDIT_MORE                      ;Room for more characters
    add eax, Boxes.Text.right
    sMin eax, [xsi].View.right, eax
    mov Boxes.Text.right, eax
    OCall xsi.Scale, NEO_VIEW_PADDING
    sub Boxes.Text.left, eax
    OCall xsi.EditLabel, addr Boxes.Text, addr cText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.BuildRows
; Purpose:    Collect the items of the open branches and measure them.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.BuildRows, uses xbx xdi xsi
  local hDC:HDC, hPrevFont:HFONT, TextSize:POINT, dLength:DWORD, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  OCall [xsi].Rows::Collection.DeleteAll
  m2z [xsi].sdExtent
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  mov xbx, [xsi].Root.pFirst
  assume xbx:ptr NEO_TREE_ITEM
  .while xbx != NULL
    m2m [xbx].dRow, [xsi].Rows.dCount, eax
    OCall [xsi].Rows::Collection.Insert, xbx
    mov eax, [xbx].dStamp
    .if eax != [xsi].dStamp || [xbx].pText == LPSTR_TEXTCALLBACK
      m2m [xbx].dStamp, [xsi].dStamp, eax
      OCall xsi.GetText, xbx, addr cText
      mov dLength, $32($invoke(StrLength, addr cText))
      m2z TextSize.x
      .if [xbx].dState & TVIS_BOLD
        OCall xsi.GetBoldFont
        mov xdi, $invoke(SelectObject, hDC, xax)
        invoke GetTextExtentPoint32, hDC, addr cText, dLength, addr TextSize
        invoke SelectObject, hDC, xdi
      .else
        invoke GetTextExtentPoint32, hDC, addr cText, dLength, addr TextSize
      .endif
      m2m [xbx].sdWidth, TextSize.x, eax
    .endif
    OCall xsi.GetPlace, xbx
    add eax, [xbx].sdWidth
    sMax [xsi].sdExtent, eax, ecx
    mov [xsi].sdExtent, ecx
    mov xbx, $OCall(xsi.GetNext, xbx, FALSE)
  .endw
  assume xbx:NOTHING
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  OCall xsi.Scale, 2*NEO_VIEW_PADDING
  add [xsi].sdExtent, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.CheckItem
; Purpose:    Check the HTREEITEM of a message. The program could have kept it after the item was deleted.
; Arguments:  Arg1: HTREEITEM.
; Return:     xax -> NEO_TREE_ITEM or NULL if it is no item.

Method NeoTreeView.CheckItem,, hItem:LPARAM
  mov xax, hItem
  .if xax != NULL
    .if xax >= TVI_ROOT                                 ;One of the TVI_xxx values
      xor eax, eax
    .elseif [xax].NEO_TREE_ITEM.dSignature != NEO_TREE_SIGNATURE
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.CompareItems
; Purpose:    Compare two items with a function of the application. pSelf -> first NEO_TREE_ITEM.
; Arguments:  Arg1: -> Second NEO_TREE_ITEM.
;             Arg2: -> TVSORTCB.
; Return:     eax < 0, 0 or > 0.

Method NeoTreeView.CompareItems, uses xbx xdi, pItem:POINTER, pSort:POINTER
  mov xbx, pSort
  mov xdi, pSelf
  mov xax, pItem
  mov xdx, [xax].NEO_TREE_ITEM.lParam
  mov xax, [xdi].NEO_TREE_ITEM.lParam
  invoke PFNTVCOMPARE ptr [xbx].TVSORTCB.lpfnCompare, xax, xdx, [xbx].TVSORTCB.lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.CompareText
; Purpose:    Compare the texts of two items for SortItems. pSelf -> first NEO_TREE_ITEM.
; Arguments:  Arg1: -> Second NEO_TREE_ITEM.
;             Arg2: -> NeoTreeView.
; Return:     eax < 0, 0 or > 0.

Method NeoTreeView.CompareText, uses xbx, pItem:POINTER, pView:POINTER
  local cText1[NEO_TEXT_MAX]:CHR, cText2[NEO_TEXT_MAX]:CHR

  mov xbx, pView
  OCall xbx::NeoTreeView.GetText, pSelf, addr cText1
  OCall xbx::NeoTreeView.GetText, pItem, addr cText2
  invoke lstrcmpi, addr cText1, addr cText2
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.DeleteItem
; Purpose:    Delete an item and its branch.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     eax = TRUE.

Method NeoTreeView.DeleteItem, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  ;The selection goes to a neighbour
  mov xdi, [xsi].pSelected
  .if xdi != NULL
    OCall xsi.IsBelow, xdi, xbx
    .if eax != FALSE || xdi == xbx
      mov xax, [xbx].pNext
      .if xax == NULL
        mov xax, [xbx].pPrev
      .endif
      .if xax == NULL
        mov xax, [xbx].pParent
        lea xdx, [xsi].Root
        .if xax == xdx
          xor eax, eax
        .endif
      .endif
      OCall xsi.Select, xax, TVC_UNKNOWN
    .endif
  .endif
  OCall xsi.FreeItems, xbx, TRUE
  lea xax, [xsi].Root
  .if xbx != xax
    OCall xsi.FreeItem, xbx, TRUE
  .endif
  assume xbx:NOTHING
  ;The rows have pointers to deleted items
  OCall [xsi].Rows::Collection.DeleteAll
  OCall xsi.Changed
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoTreeView.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  OCall xsi.Update
  mov eax, sdValue
  dec eax
  mov xbx, $OCall(xsi.ItemAtRow, eax)
  mov eax, dAction
  .if xbx == NULL
    mov eax, NAR_INVALID
    ExitMethod
  .elseif eax == NAX_SELECT
    OCall xsi.SelectUser, xbx, TVC_UNKNOWN
  .elseif eax == NAX_SHOW
    OCall xsi.ShowItem, xbx
  .elseif eax == NAX_EXPAND
    OCall xsi.Expand, xbx, TVE_EXPAND, TRUE
  .elseif eax == NAX_COLLAPSE
    OCall xsi.Expand, xbx, TVE_COLLAPSE, TRUE
  .elseif eax == NAX_TOGGLE && ([xsi].dStyle & TVS_CHECKBOXES)
    OCall xsi.ToggleCheck, xbx
  .else
    mov eax, NAR_INVALID
    ExitMethod
  .endif
  mov eax, NAR_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.Done, uses xsi
  SetObject xsi
  OCall xsi.FreeItems, addr [xsi].Root, FALSE
  .while [xsi].pFirstFree != NULL
    mov xax, [xsi].pFirstFree
    m2m [xsi].pFirstFree, [xax].NEO_TREE_ITEM.pNext, xcx
    MemFree xax
  .endw
  m2z [xsi].pLastFree
  OCall [xsi].Rows::Collection.DeleteAll                ;The items are not objects
  OCall [xsi].Rows::Collection.Done
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.EditDone
; Purpose:    The text control is closed. The parent decides if the text is taken.
; Arguments:  Arg1: -> New text or NULL.
; Return:     Nothing.

Method NeoTreeView.EditDone, uses xbx xsi, pText:PSTRING
  local Info:NMTVDISPINFO

  SetObject xsi
  mov xbx, [xsi].pEditItem
  .if xbx != NULL
    OCall xsi.FillInfo, xbx, addr Info
    m2m Info.item.pszText, pText, xax
    OCall xsi.SendNotify, addr Info, TVN_ENDLABELEDIT
    .if eax != FALSE && pText != NULL && [xsi].pEditItem != NULL
      OCall xsi.SetItemText, xbx, pText
    .endif
    m2z [xsi].pEditItem
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Expand
; Purpose:    Open or close a branch.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TVE_xxx.
;             Arg3: TRUE = always notify the parent window, FALSE = only the first time.
; Return:     eax = TRUE if something was changed.

Method NeoTreeView.Expand, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, dAction:DWORD, dNotify:DWORD
  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  mov edi, dAction
  and edi, TVE_TOGGLE
  .if edi == TVE_TOGGLE
    mov edi, TVE_EXPAND
    .if [xbx].dState & TVIS_EXPANDED
      mov edi, TVE_COLLAPSE
    .endif
  .endif
  xor eax, eax
  .if edi == TVE_EXPAND
    .if [xbx].dState & TVIS_EXPANDED
      mov eax, TRUE
      ExitMethod
    .endif
    OCall xsi.HasChildren, xbx
    .if eax == FALSE
      ExitMethod
    .endif
  .elseif edi == TVE_COLLAPSE
    .if !([xbx].dState & TVIS_EXPANDED)
      ExitMethod
    .endif
  .else
    ExitMethod
  .endif
  .if !([xbx].dState & TVIS_EXPANDEDONCE)
    mov dNotify, TRUE
  .endif
  .if dNotify != FALSE
    OCall xsi.NotifyItem, TVN_ITEMEXPANDING, edi, NULL, xbx
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
  .endif
  .if edi == TVE_EXPAND
    .if [xbx].pFirst == NULL                            ;The parent has not added items
      xor eax, eax
      ExitMethod
    .endif
    or [xbx].dState, TVIS_EXPANDED or TVIS_EXPANDEDONCE
  .else
    ;The selection does not stay in a closed branch
    .if [xsi].pSelected != NULL
      OCall xsi.IsBelow, [xsi].pSelected, xbx
      .if eax != FALSE
        OCall xsi.Select, xbx, TVC_UNKNOWN
      .endif
    .endif
    and [xbx].dState, not TVIS_EXPANDED
    .if dAction & TVE_COLLAPSERESET
      .if [xbx].sdChildren == I_CHILDRENAUTO
        mov [xbx].sdChildren, 1                         ;The button stays, to add the items again
      .endif
      OCall xsi.FreeItems, xbx, TRUE
      and [xbx].dState, not TVIS_EXPANDEDONCE
    .endif
  .endif
  OCall xsi.Changed
  .if dNotify != FALSE
    OCall xsi.NotifyItem, TVN_ITEMEXPANDED, edi, NULL, xbx
  .endif
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.FillInfo
; Purpose:    Fill a NMTVDISPINFO for the edition of a text.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> NMTVDISPINFO.
; Return:     Nothing.

Method NeoTreeView.FillInfo, uses xbx xdi, pItem:PNEO_TREE_ITEM, pInfo:POINTER
  mov xbx, pItem
  mov xdi, pInfo
  assume xdi:ptr NMTVDISPINFO
  invoke MemZero, xdi, sizeof(NMTVDISPINFO)
  mov [xdi].item.mask_, TVIF_TEXT or TVIF_HANDLE or TVIF_PARAM or TVIF_STATE
  mov [xdi].item.hItem, xbx
  mov [xdi].item.cchTextMax, NEO_TEXT_MAX
  m2m [xdi].item.lParam, [xbx].NEO_TREE_ITEM.lParam, xax
  m2m [xdi].item.state, [xbx].NEO_TREE_ITEM.dState, eax
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.FindPlace
; Purpose:    Find the item at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
;             Arg3: -> DWORD that receives TVHT_xxx.
; Return:     xax -> NEO_TREE_ITEM or NULL.

Method NeoTreeView.FindPlace, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, pFlags:PDWORD
  local Boxes:NEO_TREE_BOXES

  SetObject xsi
  OCall xsi.Update
  xor ebx, ebx
  mov edi, TVHT_NOWHERE
  mov eax, sdX
  mov ecx, sdY
  .if SDWORD ptr ecx < [xsi].View.top
    mov edi, TVHT_ABOVE
  .elseif SDWORD ptr ecx >= [xsi].View.bottom
    mov edi, TVHT_BELOW
  .elseif SDWORD ptr eax < [xsi].View.left
    mov edi, TVHT_TOLEFT
  .elseif SDWORD ptr eax >= [xsi].View.right
    mov edi, TVHT_TORIGHT
  .elseif [xsi].dRowHeight != 0
    mov eax, sdY
    sub eax, [xsi].View.top
    xor edx, edx
    div [xsi].dRowHeight
    add eax, [xsi].dTopRow
    mov xbx, $OCall(xsi.ItemAtRow, eax)
    .if xbx != NULL
      OCall xsi.GetBoxes, xbx, addr Boxes
      mov eax, sdX
      mov ecx, sdY
      mov edi, TVHT_ONITEMINDENT
      .if SDWORD ptr eax >= Boxes.Button.left && SDWORD ptr eax < Boxes.Button.right
        mov edi, TVHT_ONITEMBUTTON
      .elseif SDWORD ptr eax >= Boxes.Check.left && SDWORD ptr eax < Boxes.Check.right
        mov edi, TVHT_ONITEMSTATEICON
      .elseif SDWORD ptr eax >= Boxes.Icon.left && SDWORD ptr eax < Boxes.Icon.right
        mov edi, TVHT_ONITEMICON
      .elseif SDWORD ptr eax >= Boxes.Text.right
        mov edi, TVHT_ONITEMRIGHT
      .else
        mov edx, Boxes.Text.left
        .if [xsi].hImgNormal != 0
          mov edx, Boxes.Icon.right
        .endif
        .if SDWORD ptr eax >= edx
          mov edi, TVHT_ONITEMLABEL
        .endif
      .endif
    .endif
  .endif
  mov xcx, pFlags
  .if xcx != NULL
    mov DWORD ptr [xcx], edi
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.FreeItem
; Purpose:    Free an item without children.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TRUE = notify the parent window.
; Return:     Nothing.

Method NeoTreeView.FreeItem, uses xbx xsi, pItem:PNEO_TREE_ITEM, dNotify:DWORD
  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  .if dNotify != FALSE
    OCall xsi.NotifyItem, TVN_DELETEITEM, 0, xbx, NULL
  .endif
  .if xbx == [xsi].pSelected
    m2z [xsi].pSelected
  .endif
  .if xbx == [xsi].pDrop
    m2z [xsi].pDrop
  .endif
  .if xbx == [xsi].pMark
    m2z [xsi].pMark
  .endif
  .if xbx == [xsi].pPressItem
    m2z [xsi].pPressItem
  .endif
  .if xbx == [xsi].pEditItem
    m2z [xsi].pEditItem
  .endif
  .if xbx == [xsi].pTopItem
    m2z [xsi].pTopItem
  .endif
  OCall xsi.Unlink, xbx
  .if [xbx].pText != LPSTR_TEXTCALLBACK
    invoke StrDispose, [xbx].pText
  .endif
  dec [xsi].dCount
  ;The memory stays until Done, so CheckItem can always read it. It is used again as late as possible.
  m2z [xbx].dSignature
  m2z [xbx].pNext
  mov xax, [xsi].pLastFree
  .if xax != NULL
    mov [xax].NEO_TREE_ITEM.pNext, xbx
  .else
    mov [xsi].pFirstFree, xbx
  .endif
  mov [xsi].pLastFree, xbx
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.FreeItems
; Purpose:    Free all items below an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TRUE = notify the parent window.
; Return:     Nothing.

Method NeoTreeView.FreeItems, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, dNotify:DWORD
  SetObject xsi
  mov xbx, pItem
  ;From the deepest item back, without recursion
  mov xdi, xbx
  .while TRUE
    .while [xdi].NEO_TREE_ITEM.pLast != NULL
      mov xdi, [xdi].NEO_TREE_ITEM.pLast
    .endw
    .break .if xdi == xbx
    mov xax, [xdi].NEO_TREE_ITEM.pParent
    mov pItem, xax
    OCall xsi.FreeItem, xdi, dNotify
    mov xdi, pItem
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetAccess
; Purpose:    Describe the control or an item for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoTreeView.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  local Boxes:NEO_TREE_BOXES, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  OCall xsi.Update
  m2m [xbx].dParts, [xsi].Rows.dCount, eax
  .if [xbx].dPart == 0
    .if [xbx].pName != NULL
      or [xbx].dFlags, NAF_NAME
      OCall xsi.GetLabelName, [xbx].pName
    .endif
    mov [xbx].dType, UIA_TreeControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    .if [xsi].pSelected != NULL
      OCall xsi.GetRow, [xsi].pSelected
      inc eax
      mov [xbx].sdValue, eax
      .if eax != 0
        and [xbx].dFlags, not NAF_FOCUSED               ;The item has it
      .endif
    .endif
  .else
    mov [xbx].dType, UIA_TreeItemControlTypeId
    mov [xbx].dPatterns, NAP_SELECT
    mov eax, [xbx].dPart
    dec eax
    OCall xsi.ItemAtRow, eax
    .if xax != NULL
      mov xdi, xax
      .if xdi == [xsi].pSelected
        mov [xbx].sdValue, BST_CHECKED
      .else
        and [xbx].dFlags, not NAF_FOCUSED
      .endif
      mov eax, [xdi].NEO_TREE_ITEM.dLevel
      inc eax
      mov [xbx].dLevel, eax
      xor ecx, ecx                                      ;Position among the items of the parent
      mov xdx, xdi
      .repeat
        inc ecx
        mov xdx, [xdx].NEO_TREE_ITEM.pPrev
      .until xdx == NULL
      mov [xbx].dSetPos, ecx
      mov xdx, [xdi].NEO_TREE_ITEM.pNext
      .while xdx != NULL
        inc ecx
        mov xdx, [xdx].NEO_TREE_ITEM.pNext
      .endw
      mov [xbx].dSetSize, ecx
      mov eax, [xdi].NEO_TREE_ITEM.dState
      .if ([xsi].dStyle & TVS_CHECKBOXES) && (eax & TVIS_STATEIMAGEMASK)
        or [xbx].dPatterns, NAP_TOGGLE
        .if eax & 2000h
          mov [xbx].sdMin, BST_CHECKED
        .endif
      .endif
      .if eax & TVIS_EXPANDED
        or [xbx].dFlags, NAF_EXPANDED
      .endif
      OCall xsi.HasChildren, xdi
      .if eax != FALSE
        or [xbx].dPatterns, NAP_EXPAND
      .endif
      OCall xsi.GetBoxes, xdi, addr Boxes
      invoke IntersectRect, addr [xbx].Bounds, addr Boxes.Select, addr [xsi].View
      .if eax == FALSE
        or [xbx].dFlags, NAF_OFFSCREEN
      .endif
      .if [xbx].pName != NULL
        OCall xsi.GetText, xdi, addr cText
        DCall NULL::NeoControl.CopyAccessText, [xbx].pName, addr cText
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetBoldFont
; Purpose:    Return the font for items with TVIS_BOLD.
; Arguments:  None.
; Return:     xax = Font HANDLE.

Method NeoTreeView.GetBoldFont, uses xsi
  local Font:LOGFONT

  SetObject xsi
  .if [xsi].hBoldFont == 0
    OCall xsi.OnGetFont, 0, 0
    mov xdx, xax
    invoke GetObject, xdx, sizeof(LOGFONT), addr Font
    mov Font.lfWeight, FW_BOLD
    mov [xsi].hBoldFont, $invoke(CreateFontIndirect, addr Font)
  .endif
  mov xax, [xsi].hBoldFont
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetBoxes
; Purpose:    Compute the areas of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> NEO_TREE_BOXES.
; Return:     eax = TRUE or FALSE if a parent is closed.

Method NeoTreeView.GetBoxes, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, pBoxes:PNEO_TREE_BOXES
  local sdPad:SDWORD, sdX:SDWORD, sdMiddle:SDWORD

  SetObject xsi
  mov xbx, pBoxes
  assume xbx:ptr NEO_TREE_BOXES
  invoke MemZero, xbx, sizeof(NEO_TREE_BOXES)
  OCall xsi.GetRow, pItem
  .if eax == -1
    xor eax, eax
    ExitMethod
  .endif
  sub eax, [xsi].dTopRow
  imul eax, [xsi].dRowHeight
  add eax, [xsi].View.top
  mov [xbx].Row.top, eax
  add eax, [xsi].dRowHeight
  mov [xbx].Row.bottom, eax
  m2m [xbx].Row.left, [xsi].View.left, eax
  m2m [xbx].Row.right, [xsi].View.right, eax
  mov eax, [xbx].Row.top
  add eax, [xbx].Row.bottom
  sar eax, 1
  mov sdMiddle, eax
  mov sdPad, $32($OCall(xsi.Scale, NEO_VIEW_PADDING))

  ;From the text back to the button
  CloneRect [xbx].Text, [xbx].Row, xax
  CloneRect [xbx].Select, [xbx].Row, xax
  OCall xsi.GetPlace, pItem
  add eax, [xsi].View.left
  sub eax, [xsi].sdLeft
  mov sdX, eax
  mov [xbx].Text.left, eax
  mov xcx, pItem
  add eax, [xcx].NEO_TREE_ITEM.sdWidth
  add eax, 2                                            ;Rounding of the text output
  mov [xbx].Text.right, eax
  .if !([xsi].dStyle & TVS_FULLROWSELECT) || ([xsi].dStyle & TVS_HASLINES)
    OCall xsi.Scale, 4
    mov ecx, [xbx].Text.left
    sub ecx, eax
    mov [xbx].Select.left, ecx
    add eax, [xbx].Text.right
    mov [xbx].Select.right, eax
  .endif
  .if [xsi].hImgNormal != 0
    CloneRect [xbx].Icon, [xbx].Row, xax
    mov eax, sdX
    sub eax, sdPad
    mov [xbx].Icon.right, eax
    sub eax, [xsi].NormalSize.x
    mov [xbx].Icon.left, eax
    mov sdX, eax
  .endif
  OCall xsi.GetCheckWidth, pItem
  .if eax != 0
    mov ecx, sdX
    sub ecx, eax
    mov sdX, ecx
    mov [xbx].Check.left, ecx
    sub eax, sdPad
    add ecx, eax
    mov [xbx].Check.right, ecx
    mov ecx, eax
    shr ecx, 1
    mov edx, sdMiddle
    sub edx, ecx
    mov [xbx].Check.top, edx
    add edx, eax
    mov [xbx].Check.bottom, edx
  .endif
  mov xcx, pItem
  .if ([xsi].dStyle & TVS_HASBUTTONS) && ([xcx].NEO_TREE_ITEM.dLevel != 0 || ([xsi].dStyle & TVS_LINESATROOT))
    OCall xsi.HasChildren, pItem
    .if eax != FALSE
      CloneRect [xbx].Button, [xbx].Row, xax
      mov edi, $32($OCall(xsi.GetIndent))
      OCall xsi.Scale, 4                                ;Not on the selected area
      mov ecx, sdX
      sub ecx, eax
      mov [xbx].Button.right, ecx
      sub ecx, edi
      mov [xbx].Button.left, ecx
    .endif
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetCheckWidth
; Purpose:    Return the space for the check box or the state image of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     eax = Width in pixels.

Method NeoTreeView.GetCheckWidth, uses xsi, pItem:PNEO_TREE_ITEM
  SetObject xsi
  xor eax, eax
  mov xcx, pItem
  .if [xcx].NEO_TREE_ITEM.dState & TVIS_STATEIMAGEMASK
    .if [xsi].hImgState != 0
      OCall xsi.Scale, NEO_VIEW_PADDING
      add eax, [xsi].StateSize.x
    .elseif [xsi].dStyle & TVS_CHECKBOXES
      OCall xsi.Scale, NEO_VIEW_CHECK + NEO_VIEW_PADDING
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetExtent
; Purpose:    Return the width of the content.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoTreeView.GetExtent
  SetObject xcx
  mov eax, [xcx].sdExtent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetImage
; Purpose:    Return the image of an item for its state.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     eax = Index or a negative value.

Method NeoTreeView.GetImage, uses xbx xsi, pItem:PNEO_TREE_ITEM
  local Info:NMTVDISPINFO

  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  .if xbx == [xsi].pSelected
    mov eax, [xbx].sdSelImage
    .if eax == I_IMAGECALLBACK
      invoke MemZero, addr Info, sizeof(NMTVDISPINFO)
      mov Info.item.mask_, TVIF_SELECTEDIMAGE
      mov Info.item.hItem, xbx
      m2m Info.item.lParam, [xbx].lParam, xax
      m2m Info.item.state, [xbx].dState, eax
      OCall xsi.SendNotify, addr Info, TVN_GETDISPINFO
      mov eax, Info.item.iSelectedImage
    .endif
  .else
    mov eax, [xbx].sdImage
    .if ([xbx].dState & TVIS_EXPANDED) && SDWORD ptr [xbx].sdExpImage >= 0
      mov eax, [xbx].sdExpImage
    .endif
    .if eax == I_IMAGECALLBACK
      invoke MemZero, addr Info, sizeof(NMTVDISPINFO)
      mov Info.item.mask_, TVIF_IMAGE
      mov Info.item.hItem, xbx
      m2m Info.item.lParam, [xbx].lParam, xax
      m2m Info.item.state, [xbx].dState, eax
      OCall xsi.SendNotify, addr Info, TVN_GETDISPINFO
      mov eax, Info.item.iImage
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetIndent
; Purpose:    Return the space for each level.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoTreeView.GetIndent, uses xsi
  SetObject xsi
  mov eax, [xsi].sdIndent
  .if eax == 0
    OCall xsi.Scale, NTV_INDENT
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetItem
; Purpose:    Convert a HTREEITEM of a message.
; Arguments:  Arg1: HTREEITEM, TVI_ROOT or NULL.
; Return:     xax -> NEO_TREE_ITEM or NULL if it is no item.

Method NeoTreeView.GetItem,, hItem:LPARAM
  SetObject xcx
  mov xax, hItem
  .if xax == NULL || xax == TVI_ROOT
    lea xax, [xcx].Root
  .else
    OCall xcx.CheckItem, xax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetNext
; Purpose:    Return the item below an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TRUE = items of closed branches too.
; Return:     xax -> NEO_TREE_ITEM or NULL.

Method NeoTreeView.GetNext,, pItem:PNEO_TREE_ITEM, dClosed:DWORD
  mov xdx, pItem
  mov xax, [xdx].NEO_TREE_ITEM.pFirst
  .if xax != NULL && (dClosed != FALSE || ([xdx].NEO_TREE_ITEM.dState & TVIS_EXPANDED))
    ExitMethod
  .endif
  xor eax, eax
  .while xdx != NULL
    mov xax, [xdx].NEO_TREE_ITEM.pNext
    .break .if xax != NULL
    mov xdx, [xdx].NEO_TREE_ITEM.pParent
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetPlace
; Purpose:    Return the start of the text of an item in the content.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     eax = X position in pixels.

Method NeoTreeView.GetPlace, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM
  SetObject xsi
  mov xbx, pItem
  mov edi, $32($OCall(xsi.GetIndent))
  mov eax, [xbx].NEO_TREE_ITEM.dLevel
  .if ([xsi].dStyle & TVS_LINESATROOT) && ([xsi].dStyle & (TVS_HASBUTTONS or TVS_HASLINES))
    inc eax
  .endif
  imul edi, eax
  OCall xsi.Scale, NEO_VIEW_PADDING
  add edi, eax
  OCall xsi.GetCheckWidth, xbx
  add edi, eax
  .if [xsi].hImgNormal != 0
    OCall xsi.Scale, NEO_VIEW_PADDING
    add edi, eax
    add edi, [xsi].NormalSize.x
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetRow
; Purpose:    Return the row of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     eax = Row or -1 if a parent is closed.

Method NeoTreeView.GetRow, uses xbx xsi, pItem:PNEO_TREE_ITEM
  SetObject xsi
  OCall xsi.Update
  mov xbx, pItem
  .if xbx != NULL
    OCall xsi.ItemAtRow, [xbx].NEO_TREE_ITEM.dRow
    .if xax == xbx
      mov eax, [xbx].NEO_TREE_ITEM.dRow
      ExitMethod
    .endif
  .endif
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetRowCount
; Purpose:    Return the number of rows.
; Arguments:  None.
; Return:     eax = Number of rows.

Method NeoTreeView.GetRowCount
  SetObject xcx
  mov eax, [xcx].Rows.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetRowHeight
; Purpose:    Return the height of a row.
; Arguments:  None.
; Return:     eax = Height in pixels.

Method NeoTreeView.GetRowHeight, uses xbx xsi
  SetObject xsi
  mov eax, [xsi].sdUserHeight
  .if eax == 0
    mov ebx, $32($ACall(xsi.GetRowHeight))
    .if [xsi].hImgNormal != 0
      OCall xsi.Scale, 4
      add eax, [xsi].NormalSize.y
      sMax ebx, eax, ebx
    .endif
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.GetText
; Purpose:    Return the text of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> Buffer with NEO_TEXT_MAX characters.
; Return:     Nothing.

Method NeoTreeView.GetText, uses xbx xsi, pItem:PNEO_TREE_ITEM, pBuffer:PSTRING
  local Info:NMTVDISPINFO

  SetObject xsi
  mov xax, pBuffer
  mov CHR ptr [xax], 0
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  mov xax, [xbx].pText
  .if xax == LPSTR_TEXTCALLBACK
    invoke MemZero, addr Info, sizeof(NMTVDISPINFO)
    mov Info.item.mask_, TVIF_TEXT
    mov Info.item.hItem, xbx
    m2m Info.item.lParam, [xbx].lParam, xax
    m2m Info.item.state, [xbx].dState, eax
    m2m Info.item.pszText, pBuffer, xax
    mov Info.item.cchTextMax, NEO_TEXT_MAX
    OCall xsi.SendNotify, addr Info, TVN_GETDISPINFO
    mov xax, Info.item.pszText
    .if xax != NULL && xax != pBuffer && xax != LPSTR_TEXTCALLBACK
      invoke StrCCopy, pBuffer, Info.item.pszText, NEO_TEXT_MAX - 1
    .endif
  .elseif xax != NULL
    invoke StrCCopy, pBuffer, [xbx].pText, NEO_TEXT_MAX - 1
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.HasChildren
; Purpose:    Find out if an item has children, or if the parent window says so.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     eax = TRUE if it has children.

Method NeoTreeView.HasChildren, uses xbx xsi, pItem:PNEO_TREE_ITEM
  local Info:NMTVDISPINFO

  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  xor eax, eax
  .if [xbx].pFirst != NULL
    inc eax
  .elseif [xbx].sdChildren == I_CHILDRENCALLBACK
    invoke MemZero, addr Info, sizeof(NMTVDISPINFO)
    mov Info.item.mask_, TVIF_CHILDREN
    mov Info.item.hItem, xbx
    m2m Info.item.lParam, [xbx].lParam, xax
    m2m Info.item.state, [xbx].dState, eax
    OCall xsi.SendNotify, addr Info, TVN_GETDISPINFO
    xor eax, eax
    .if Info.item.cChildren != 0
      inc eax
    .endif
  .elseif SDWORD ptr [xbx].sdChildren > 0
    inc eax
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.IsBelow
; Purpose:    Find out if an item belongs to the branch of another item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> NEO_TREE_ITEM, start of the branch.
; Return:     eax = TRUE if it is below of it.

Method NeoTreeView.IsBelow,, pItem:PNEO_TREE_ITEM, pBranch:PNEO_TREE_ITEM
  mov xdx, pItem
  xor eax, eax
  .while xdx != NULL
    mov xdx, [xdx].NEO_TREE_ITEM.pParent
    .if xdx == pBranch && xdx != NULL
      inc eax
      .break
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.IsTextBefore
; Purpose:    Compare a text with the text of an item.
; Arguments:  Arg1: -> Text.
;             Arg2: -> NEO_TREE_ITEM.
; Return:     eax = TRUE if the text comes first.

Method NeoTreeView.IsTextBefore,, pText:PSTRING, pItem:PNEO_TREE_ITEM
  local cText[NEO_TEXT_MAX]:CHR

  SetObject xcx
  OCall xcx.GetText, pItem, addr cText
  invoke lstrcmpi, pText, addr cText
  shr eax, 31                                           ;Sign
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.ItemAtRow
; Purpose:    Return the item of a row.
; Arguments:  Arg1: Row.
; Return:     xax -> NEO_TREE_ITEM or NULL.

Method NeoTreeView.ItemAtRow,, dRow:DWORD
  SetObject xcx
  mov edx, dRow
  xor eax, eax
  .if edx < [xcx].Rows.dCount
    mov xax, [xcx].Rows.pItems
    mov xax, [xax + sizeof(POINTER)*xdx]
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Layout
; Purpose:    Collect the rows and arrange the scrollbars. The first visible item stays the first one.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.Layout, uses xbx xsi
  SetObject xsi
  .if [xsi].BarH.hWnd != 0
    mov [xsi].dDirty, FALSE
    OCall xsi.BuildRows
    mov xbx, [xsi].pTopItem
    .if xbx != NULL
      OCall xsi.ItemAtRow, [xbx].NEO_TREE_ITEM.dRow
      .if xax == xbx
        m2m [xsi].dTopRow, [xbx].NEO_TREE_ITEM.dRow, eax
      .endif
    .endif
    ACall xsi.Layout
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Link
; Purpose:    Place an item in the tree.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> Parent.
;             Arg3: -> Previous item with the same parent, NULL = first place.
; Return:     Nothing.

Method NeoTreeView.Link, uses xbx xdi, pItem:PNEO_TREE_ITEM, pParent:PNEO_TREE_ITEM, pAfter:PNEO_TREE_ITEM
  mov xbx, pItem
  mov xdi, pParent
  assume xbx:ptr NEO_TREE_ITEM, xdi:ptr NEO_TREE_ITEM
  mov [xbx].pParent, xdi
  mov eax, [xdi].dLevel
  inc eax
  mov [xbx].dLevel, eax
  mov xdx, pAfter
  mov [xbx].pPrev, xdx
  .if xdx == NULL
    mov xax, [xdi].pFirst
    mov [xdi].pFirst, xbx
  .else
    mov xax, [xdx].NEO_TREE_ITEM.pNext
    mov [xdx].NEO_TREE_ITEM.pNext, xbx
  .endif
  mov [xbx].pNext, xax
  .if xax == NULL
    mov [xdi].pLast, xbx
  .else
    mov [xax].NEO_TREE_ITEM.pPrev, xbx
  .endif
  assume xbx:NOTHING, xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.NewFont
; Purpose:    The font has changed: measure all texts again.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.NewFont, uses xsi
  SetObject xsi
  inc [xsi].dStamp
  .if [xsi].hBoldFont != 0
    invoke DeleteObject, [xsi].hBoldFont
    m2z [xsi].hBoldFont
  .endif
  OCall xsi.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.NotifyItem
; Purpose:    Send a notification with NMTREEVIEW.
; Arguments:  Arg1: TVN_xxx.
;             Arg2: Action.
;             Arg3: -> Old NEO_TREE_ITEM or NULL.
;             Arg4: -> New NEO_TREE_ITEM or NULL.
; Return:     eax = Result of the parent.

Method NeoTreeView.NotifyItem, uses xsi, dCode:DWORD, dAction:DWORD, pOld:PNEO_TREE_ITEM, pNew:PNEO_TREE_ITEM
  local Info:NMTREEVIEW

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMTREEVIEW)
  m2m Info.action, dAction, eax
  mov xcx, pOld
  .if xcx != NULL
    mov Info.itemOld.mask_, TVIF_HANDLE or TVIF_PARAM or TVIF_STATE
    mov Info.itemOld.hItem, xcx
    m2m Info.itemOld.lParam, [xcx].NEO_TREE_ITEM.lParam, xax
    m2m Info.itemOld.state, [xcx].NEO_TREE_ITEM.dState, eax
  .endif
  mov xcx, pNew
  .if xcx != NULL
    mov Info.itemNew.mask_, TVIF_HANDLE or TVIF_PARAM or TVIF_STATE
    mov Info.itemNew.hItem, xcx
    m2m Info.itemNew.lParam, [xcx].NEO_TREE_ITEM.lParam, xax
    m2m Info.itemNew.state, [xcx].NEO_TREE_ITEM.dState, eax
  .endif
  m2m Info.ptDrag.x, [xsi].sdDragX, eax
  m2m Info.ptDrag.y, [xsi].sdDragY, eax
  OCall xsi.SendNotify, addr Info, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Rows::Collection.Init, xsi, 64, 256, COL_MAX_CAPACITY
  mov [xsi].Root.dState, TVIS_EXPANDED
  mov [xsi].Root.dLevel, -1
  invoke GetWindowLongPtr, [xsi].hWnd, GWL_STYLE
  OCall xsi.TakeStyle, eax
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnDeleteItem
; Purpose:    Event procedure for TVM_DELETEITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnDeleteItem,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItem, lParam
  .if xax != NULL
    mov xdx, xax
    SetObject xcx
    OCall xcx.DeleteItem, xdx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnDestroy
; Purpose:    Event procedure for WM_DESTROY message. The parent can free the values of the items.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.EndEdit, FALSE
  OCall [xsi].Rows::Collection.DeleteAll
  OCall xsi.FreeItems, addr [xsi].Root, TRUE
  ACall xsi.OnDestroy, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnDpiParent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnDpiParent, wParam, lParam
  OCall xsi.NewFont
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnEditLabel
; Purpose:    Event procedure for TVM_EDITLABEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Window HANDLE of the text control or 0.

Method NeoTreeView.OnEditLabel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CheckItem, lParam
  .if xax != NULL
    SetObject xcx
    OCall xcx.BeginEdit, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnEndEditNow
; Purpose:    Event procedure for TVM_ENDEDITLABELNOW message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnEndEditNow,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor edx, edx
  .if wParam == FALSE                                   ;TRUE = cancel
    inc edx
  .endif
  OCall xcx.EndEdit, edx
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnEnsure
; Purpose:    Event procedure for TVM_ENSUREVISIBLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the tree was scrolled.

Method NeoTreeView.OnEnsure, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dTopRow
  OCall xsi.CheckItem, lParam
  .if xax != NULL
    OCall xsi.ShowItem, lParam
  .endif
  xor eax, eax
  .if ebx != [xsi].dTopRow
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnExpand
; Purpose:    Event procedure for TVM_EXPAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnExpand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CheckItem, lParam
  .if xax != NULL
    OCall xsi.Expand, lParam, DWORD ptr wParam, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetBkColor
; Purpose:    Event procedure for TVM_GETBKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoTreeView.OnGetBkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrBack
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetCount
; Purpose:    Event procedure for TVM_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoTreeView.OnGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetEdit
; Purpose:    Event procedure for TVM_GETEDITCONTROL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Value.

Method NeoTreeView.OnGetEdit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hEdit
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetExStyle
; Purpose:    Event procedure for TVM_GETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TVS_EX_xxx.

Method NeoTreeView.OnGetExStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dExStyle
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetHeight
; Purpose:    Event procedure for TVM_GETITEMHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height of a row in pixels.

Method NeoTreeView.OnGetHeight,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetRowHeight
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetImageList
; Purpose:    Event procedure for TVM_GETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Image list HANDLE or 0.

Method NeoTreeView.OnGetImageList,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImgNormal
  .if wParam == TVSIL_STATE
    mov xax, [xcx].hImgState
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetIndent
; Purpose:    Event procedure for TVM_GETINDENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width in pixels.

Method NeoTreeView.OnGetIndent,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetIndent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetItem
; Purpose:    Event procedure for TVM_GETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnGetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xdi, lParam
  assume xdi:ptr TVITEMEX
  mov xbx, $OCall(xsi.CheckItem, [xdi].hItem)
  .if xbx != NULL
    assume xbx:ptr NEO_TREE_ITEM
    .if ([xdi].mask_ & TVIF_TEXT) && [xdi].pszText != NULL && [xdi].cchTextMax > 0
      OCall xsi.GetText, xbx, addr cText
      mov eax, [xdi].cchTextMax
      dec eax
      mov dLength, eax
      invoke StrCCopy, [xdi].pszText, addr cText, dLength
    .endif
    .if [xdi].mask_ & TVIF_IMAGE
      m2m [xdi].iImage, [xbx].sdImage, eax
    .endif
    .if [xdi].mask_ & TVIF_SELECTEDIMAGE
      m2m [xdi].iSelectedImage, [xbx].sdSelImage, eax
    .endif
    .if [xdi].mask_ & TVIF_EXPANDEDIMAGE
      m2m [xdi].iExpandedImage, [xbx].sdExpImage, eax
    .endif
    .if [xdi].mask_ & TVIF_PARAM
      m2m [xdi].lParam, [xbx].lParam, xax
    .endif
    .if [xdi].mask_ & TVIF_CHILDREN
      OCall xsi.HasChildren, xbx
      mov [xdi].cChildren, eax
    .endif
    .if [xdi].mask_ & TVIF_INTEGRAL
      mov [xdi].iIntegral, 1
    .endif
    ;The state is returned always, as in Windows
    m2m [xdi].state, [xbx].dState, eax
    mov eax, TRUE
    assume xbx:NOTHING
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetItemRect
; Purpose:    Event procedure for TVM_GETITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the item is visible.

Method NeoTreeView.OnGetItemRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local pItem:POINTER, Boxes:NEO_TREE_BOXES

  SetObject xsi
  mov xbx, lParam
  mov xax, HTREEITEM ptr [xbx]                          ;The RECT starts with the item
  mov pItem, $OCall(xsi.CheckItem, xax)
  .if xax != NULL
    OCall xsi.GetBoxes, pItem, addr Boxes
  .endif
  .if eax != FALSE
    .if wParam != FALSE                                 ;Only the text
      CloneRect RECT ptr [xbx], Boxes.Text, xax
    .else
      CloneRect RECT ptr [xbx], Boxes.Row, xax
    .endif
    ;Visible?
    mov eax, [xbx].RECT.top
    mov ecx, [xbx].RECT.bottom
    .if SDWORD ptr eax < [xsi].View.bottom && SDWORD ptr ecx > [xsi].View.top
      mov eax, TRUE
    .else
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetLineColor
; Purpose:    Event procedure for TVM_GETLINECOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoTreeView.OnGetLineColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrLine
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetMarkColor
; Purpose:    Event procedure for TVM_GETINSERTMARKCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoTreeView.OnGetMarkColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrMark
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetNextItem
; Purpose:    Event procedure for TVM_GETNEXTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HTREEITEM or NULL.

Method NeoTreeView.OnGetNextItem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.GetItem, lParam)
  .if xax == NULL                                       ;Only the item is wrong, others need none
    mov eax, DWORD ptr wParam
    .if eax == TVGN_NEXT || eax == TVGN_PREVIOUS || eax == TVGN_PARENT || eax == TVGN_CHILD || \
        eax == TVGN_NEXTVISIBLE || eax == TVGN_PREVIOUSVISIBLE
      xor eax, eax
      ExitMethod
    .endif
  .endif
  assume xbx:ptr NEO_TREE_ITEM
  mov eax, DWORD ptr wParam
  .if eax == TVGN_ROOT
    mov xax, [xsi].Root.pFirst
  .elseif eax == TVGN_NEXT
    mov xax, [xbx].pNext
  .elseif eax == TVGN_PREVIOUS
    mov xax, [xbx].pPrev
  .elseif eax == TVGN_PARENT
    mov xax, [xbx].pParent
    lea xdx, [xsi].Root
    .if xax == xdx
      xor eax, eax
    .endif
  .elseif eax == TVGN_CHILD
    mov xax, [xbx].pFirst
  .elseif eax == TVGN_CARET || eax == TVGN_NEXTSELECTED
    mov xax, [xsi].pSelected
    .if wParam == TVGN_NEXTSELECTED && lParam != 0
      xor eax, eax                                      ;There is only one
    .endif
  .elseif eax == TVGN_DROPHILITE
    mov xax, [xsi].pDrop
  .elseif eax == TVGN_FIRSTVISIBLE
    OCall xsi.Update
    OCall xsi.ItemAtRow, [xsi].dTopRow
  .elseif eax == TVGN_LASTVISIBLE                       ;Last one of the open branches
    OCall xsi.Update
    mov eax, [xsi].Rows.dCount
    dec eax
    OCall xsi.ItemAtRow, eax
  .elseif eax == TVGN_NEXTVISIBLE || eax == TVGN_PREVIOUSVISIBLE
    OCall xsi.GetRow, xbx
    .if eax == -1
      xor eax, eax
    .else
      .if wParam == TVGN_NEXTVISIBLE
        inc eax
      .else
        dec eax
      .endif
      OCall xsi.ItemAtRow, eax
    .endif
  .else
    xor eax, eax
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetPartRect
; Purpose:    Event procedure for TVM_GETITEMPARTRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnGetPartRect, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Boxes:NEO_TREE_BOXES

  SetObject xsi
  mov xbx, lParam
  OCall xsi.CheckItem, [xbx].TVGETITEMPARTRECTINFO.hti
  .if xax != NULL
    OCall xsi.GetBoxes, [xbx].TVGETITEMPARTRECTINFO.hti, addr Boxes
  .endif
  .if eax != FALSE
    mov xcx, [xbx].TVGETITEMPARTRECTINFO.prc
    CloneRect RECT ptr [xcx], Boxes.Button, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetSearch
; Purpose:    Event procedure for TVM_GETISEARCHSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Length of the typed text.

Method NeoTreeView.OnGetSearch, uses xbx, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  lea xbx, [xcx].cSearch
  .if lParam != 0
    invoke StrCopy, lParam, xbx
  .endif
  invoke StrLength, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetSelCount
; Purpose:    Event procedure for TVM_GETSELECTEDCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of selected items.

Method NeoTreeView.OnGetSelCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if [xcx].pSelected != NULL
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetState
; Purpose:    Event procedure for TVM_GETITEMSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TVIS_xxx.

Method NeoTreeView.OnGetState,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CheckItem, wParam
  .if xax != NULL
    mov eax, [xax].NEO_TREE_ITEM.dState
    and eax, DWORD ptr lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetTextColor
; Purpose:    Event procedure for TVM_GETTEXTCOLOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Value.

Method NeoTreeView.OnGetTextColor,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dClrText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnGetVisCount
; Purpose:    Event procedure for TVM_GETVISIBLECOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of rows that are completely visible.

Method NeoTreeView.OnGetVisCount, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.Update
  OCall xsi.GetPageRows
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnHitTest
; Purpose:    Event procedure for TVM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HTREEITEM or NULL.

Method NeoTreeView.OnHitTest, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.FindPlace, [xbx].TVHITTESTINFO.pt.x, [xbx].TVHITTESTINFO.pt.y, \
                        addr [xbx].TVHITTESTINFO.flags
  mov [xbx].TVHITTESTINFO.hItem, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnInsertItem
; Purpose:    Event procedure for TVM_INSERTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = HTREEITEM or NULL.

Method NeoTreeView.OnInsertItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local pParent:POINTER, pAfter:POINTER, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xdi, lParam
  mov pParent, $OCall(xsi.GetItem, [xdi].TVINSERTSTRUCT.hParent)
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, [xsi].pFirstFree                             ;The one that was deleted first
  .if xbx != NULL
    mov xax, [xbx].NEO_TREE_ITEM.pNext
    mov [xsi].pFirstFree, xax
    .if xax == NULL
      mov [xsi].pLastFree, xax
    .endif
    invoke MemZero, xbx, sizeof(NEO_TREE_ITEM)
    mov xax, xbx
  .else
    MemAlloc sizeof(NEO_TREE_ITEM), MEM_INIT_ZERO
  .endif
  .if xax == NULL
    ExitMethod
  .endif
  mov xbx, xax
  assume xbx:ptr NEO_TREE_ITEM
  mov [xbx].sdExpImage, I_IMAGENONE
  mov [xbx].sdChildren, I_CHILDRENAUTO
  mov [xbx].dRow, -1
  .if [xsi].dStyle & TVS_CHECKBOXES
    mov [xbx].dState, 1000h                             ;Not checked
  .endif
  mov xax, pParent
  mov xdx, [xax].NEO_TREE_ITEM.pLast
  mov xcx, [xdi].TVINSERTSTRUCT.hInsertAfter
  .if xcx == TVI_FIRST
    xor edx, edx
  .elseif xcx != TVI_LAST && xcx != TVI_SORT && xcx != TVI_ROOT && xcx != NULL
    OCall xsi.CheckItem, [xdi].TVINSERTSTRUCT.hInsertAfter
    .if xax == NULL                                     ;Put it at the end
      mov xax, pParent
      mov xax, [xax].NEO_TREE_ITEM.pLast
    .endif
    mov xdx, xax
  .endif
  mov pAfter, xdx
  mov [xbx].dSignature, NEO_TREE_SIGNATURE              ;After the check: hInsertAfter can be the old use
  inc [xsi].dCount                                      ;  of this memory

  ;The parent window can ask for the item during the notifications of PutItem
  OCall xsi.Link, xbx, pParent, pAfter
  OCall xsi.PutItem, xbx, addr [xdi].TVINSERTSTRUCT.itemex
  .if [xdi].TVINSERTSTRUCT.hInsertAfter == TVI_SORT
    OCall xsi.Unlink, xbx
    OCall xsi.GetText, xbx, addr cText
    mov xax, pParent
    mov xax, [xax].NEO_TREE_ITEM.pFirst
    mov xdi, xax
    m2z pAfter
    .while xdi != NULL
      OCall xsi.IsTextBefore, addr cText, xdi
      .break .if eax != FALSE
      mov pAfter, xdi
      mov xdi, [xdi].NEO_TREE_ITEM.pNext
    .endw
    OCall xsi.Link, xbx, pParent, pAfter
  .endif
  assume xbx:NOTHING
  OCall xsi.Changed
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Info:NMTVKEYDOWN, dKey:DWORD

  SetObject xsi
  m2m dKey, DWORD ptr wParam, eax
  mov Info.wVKey, ax
  m2z Info.flags
  OCall xsi.SendNotify, addr Info, TVN_KEYDOWN
  OCall xsi.Update
  mov xbx, [xsi].pSelected
  mov edi, $32($OCall(xsi.GetRow, xbx))
  mov eax, dKey
  .if eax == VK_RETURN
    OCall xsi.SendNotify, NULL, NM_RETURN               ;Last call, it can destroy the object
    xor eax, eax
    ExitMethod
  .elseif [xsi].Rows.dCount == 0
    xor eax, eax
    ExitMethod
  .elseif eax == VK_HOME || xbx == NULL
    xor edi, edi
  .elseif eax == VK_END
    mov edi, [xsi].Rows.dCount
    dec edi
  .elseif eax == VK_UP
    .if edi != 0
      dec edi
    .endif
  .elseif eax == VK_DOWN
    inc edi
  .elseif eax == VK_PRIOR
    OCall xsi.GetPageRows
    sub edi, eax
    .if CARRY?
      xor edi, edi
    .endif
  .elseif eax == VK_NEXT
    OCall xsi.GetPageRows
    add edi, eax
  .elseif eax == VK_LEFT || eax == VK_BACK
    .if ([xbx].NEO_TREE_ITEM.dState & TVIS_EXPANDED) && eax == VK_LEFT
      OCall xsi.Expand, xbx, TVE_COLLAPSE, TRUE
    .else
      mov xax, [xbx].NEO_TREE_ITEM.pParent
      lea xdx, [xsi].Root
      .if xax != xdx
        OCall xsi.SelectUser, xax, TVC_BYKEYBOARD
      .endif
    .endif
    xor eax, eax
    ExitMethod
  .elseif eax == VK_RIGHT
    .if [xbx].NEO_TREE_ITEM.dState & TVIS_EXPANDED
      mov xax, [xbx].NEO_TREE_ITEM.pFirst
      .if xax != NULL
        OCall xsi.SelectUser, xax, TVC_BYKEYBOARD
      .endif
    .else
      OCall xsi.Expand, xbx, TVE_EXPAND, TRUE
    .endif
    xor eax, eax
    ExitMethod
  .elseif eax == VK_ADD || eax == VK_SUBTRACT
    mov edx, TVE_EXPAND
    .if eax == VK_SUBTRACT
      mov edx, TVE_COLLAPSE
    .endif
    mov edi, edx
    OCall xsi.Expand, xbx, edi, TRUE
    xor eax, eax
    ExitMethod
  .elseif eax == VK_MULTIPLY
    ;Open all branches below the item
    mov xdi, xbx
    .while xdi != NULL
      OCall xsi.Expand, xdi, TVE_EXPAND, TRUE
      mov xdi, $OCall(xsi.GetNext, xdi, FALSE)
      .break .if xdi == NULL
      OCall xsi.IsBelow, xdi, xbx
      .break .if eax == FALSE
    .endw
    xor eax, eax
    ExitMethod
  .elseif eax == VK_SPACE
    .if [xsi].dStyle & TVS_CHECKBOXES
      invoke GetMessageTime
      sub eax, [xsi].dSearchTime
      .if eax > 1000 || [xsi].cSearch[0] == 0           ;Not a part of a typed text
        OCall xsi.ToggleCheck, xbx
      .endif
    .endif
    xor eax, eax
    ExitMethod
  .elseif eax == VK_F2
    .if [xsi].dStyle & TVS_EDITLABELS
      OCall xsi.BeginEdit, xbx
    .endif
    xor eax, eax
    ExitMethod
  .else
    xor eax, eax
    ExitMethod
  .endif
  mov eax, [xsi].Rows.dCount
  dec eax
  uMin edi, eax, edi
  OCall xsi.ItemAtRow, edi
  .if xax != NULL
    OCall xsi.SelectUser, xax, TVC_BYKEYBOARD
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnKillFocus, wParam, lParam
  invoke KillTimer, [xsi].hWnd, NTV_TIMER_EDIT
  OCall xsi.SendNotify, NULL, NM_KILLFOCUS              ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnLButtonDown
; Purpose:    Event procedure for WM_LBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnLButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, [xsi].dCtlState
  and eax, NEOS_FOCUSED
  mov [xsi].dHadFocus, eax                              ;Before the click
  ACall xsi.OnLButtonDown, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnRButtonDown
; Purpose:    Event procedure for WM_RBUTTONDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnRButtonDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    invoke SetFocus, [xsi].hWnd
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message. The selection does not change, as in Windows.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .ifBitClr [xsi].dCtlState, NEOS_DISABLED
    OCall xsi.SendNotify, NULL, NM_RCLICK
    .if eax == 0
      OCall xsi.DefProc, WM_RBUTTONUP, wParam, lParam   ;WM_CONTEXTMENU for the parent
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSelectItem
; Purpose:    Event procedure for TVM_SELECTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnSelectItem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.CheckItem, lParam)
  .if xax == NULL && lParam != 0
    ExitMethod
  .endif
  mov eax, DWORD ptr wParam
  and eax, 0FFh                                         ;Without TVSI_NOSINGLEEXPAND
  .if eax == TVGN_CARET
    OCall xsi.Select, xbx, TVC_UNKNOWN
  .elseif eax == TVGN_DROPHILITE
    mov xax, [xsi].pDrop
    .if xax != NULL
      and [xax].NEO_TREE_ITEM.dState, not TVIS_DROPHILITED
    .endif
    mov [xsi].pDrop, xbx
    .if xbx != NULL
      or [xbx].NEO_TREE_ITEM.dState, TVIS_DROPHILITED
    .endif
    OCall xsi.Invalidate
    mov eax, TRUE
  .elseif eax == TVGN_FIRSTVISIBLE && xbx != NULL
    OCall xsi.ShowItem, xbx
    mov ebx, $32($OCall(xsi.GetRow, xbx))
    OCall xsi.SetTopRow, ebx
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetBkColor
; Purpose:    Event procedure for TVM_SETBKCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoTreeView.OnSetBkColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrBack
  mov eax, DWORD ptr lParam
  .if eax == -1
    mov eax, NEO_CLR_DEFAULT
  .endif
  mov [xsi].dClrBack, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetExStyle
; Purpose:    Event procedure for TVM_SETEXTENDEDSTYLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnSetExStyle,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  mov edx, eax
  not edx
  and edx, [xcx].dExStyle
  and eax, DWORD ptr lParam
  or eax, edx
  mov [xcx].dExStyle, eax
  xor eax, eax                                          ;S_OK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetFocus
; Purpose:    Event procedure for WM_SETFOCUS message. Without a selection the first item is selected.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnSetFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFocus, wParam, lParam
  .if [xsi].pSelected == NULL && [xsi].Root.pFirst != NULL && [xsi].dPressedPart == NEO_PART_NONE
    invoke GetKeyState, VK_LBUTTON
    .if !(eax & 8000h)                                  ;A click selects its own item
      OCall xsi.Select, [xsi].Root.pFirst, TVC_UNKNOWN
    .endif
  .endif
  OCall xsi.SendNotify, NULL, NM_SETFOCUS               ;Last call, it can destroy the object
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetFont
; Purpose:    Event procedure for WM_SETFONT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnSetFont, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  ACall xsi.OnSetFont, wParam, lParam
  OCall xsi.NewFont
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetHeight
; Purpose:    Event procedure for TVM_SETITEMHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous height.

Method NeoTreeView.OnSetHeight, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($OCall(xsi.GetRowHeight))
  mov eax, DWORD ptr wParam
  .if SDWORD ptr eax <= 0                               ;-1 = standard
    xor eax, eax
  .elseif !([xsi].dStyle & TVS_NONEVENHEIGHT)
    .if eax > 1
      and eax, -2
    .endif
  .endif
  mov [xsi].sdUserHeight, eax
  OCall xsi.Changed
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetImageList
; Purpose:    Event procedure for TVM_SETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoTreeView.OnSetImageList, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local ImgSize:POINT

  SetObject xsi
  m2z ImgSize.x
  m2z ImgSize.y
  .if lParam != 0
    invoke ImageList_GetIconSize, lParam, addr ImgSize.x, addr ImgSize.y
  .endif
  lea xdx, [xsi].hImgNormal
  lea xcx, [xsi].NormalSize
  .if wParam == TVSIL_STATE
    lea xdx, [xsi].hImgState
    lea xcx, [xsi].StateSize
  .endif
  mov xbx, HIMAGELIST ptr [xdx]
  m2m HIMAGELIST ptr [xdx], lParam, xax
  m2m [xcx].POINT.x, ImgSize.x, eax
  m2m [xcx].POINT.y, ImgSize.y, eax
  OCall xsi.Changed
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetIndent
; Purpose:    Event procedure for TVM_SETINDENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnSetIndent,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  m2m [xcx].sdIndent, DWORD ptr wParam, eax
  OCall xcx.Changed
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetItem
; Purpose:    Event procedure for TVM_SETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnSetItem, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  OCall xsi.CheckItem, [xax].TVITEM.hItem
  .if xax != NULL
    mov xdx, xax
    OCall xsi.PutItem, xdx, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetLineColor
; Purpose:    Event procedure for TVM_SETLINECOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoTreeView.OnSetLineColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrLine
  mov eax, DWORD ptr lParam
  .if eax == -1
    mov eax, NEO_CLR_DEFAULT
  .endif
  mov [xsi].dClrLine, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetMark
; Purpose:    Event procedure for TVM_SETINSERTMARK message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnSetMark, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CheckItem, lParam
  .if xax == NULL && lParam != 0
    ExitMethod
  .endif
  mov [xsi].pMark, xax
  m2m [xsi].dMarkAfter, DWORD ptr wParam, eax
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetMarkColor
; Purpose:    Event procedure for TVM_SETINSERTMARKCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoTreeView.OnSetMarkColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrMark
  mov eax, DWORD ptr lParam
  .if eax == -1
    mov eax, NEO_CLR_DEFAULT
  .endif
  mov [xsi].dClrMark, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSetTextColor
; Purpose:    Event procedure for TVM_SETTEXTCOLOR message. CLR_DEFAULT = color of the theme.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Previous color.

Method NeoTreeView.OnSetTextColor, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, [xsi].dClrText
  mov eax, DWORD ptr lParam
  .if eax == -1
    mov eax, NEO_CLR_DEFAULT
  .endif
  mov [xsi].dClrText, eax
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSortCallback
; Purpose:    Event procedure for TVM_SORTCHILDRENCB message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnSortCallback, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  mov xbx, $OCall(xsi.GetItem, [xax].TVSORTCB.hParent)
  .if xax == NULL
    ExitMethod
  .endif
  OCall xsi.SortChildren, xbx, $MethodAddr(NeoTreeView.CompareItems), lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnSortChildren
; Purpose:    Event procedure for TVM_SORTCHILDREN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.OnSortChildren, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, $OCall(xsi.GetItem, lParam)
  .if xax == NULL
    ExitMethod
  .endif
  OCall xsi.SortChildren, xbx, $MethodAddr(NeoTreeView.CompareText), xsi
  .if wParam != FALSE                                   ;The branches too
    mov xdi, [xbx].NEO_TREE_ITEM.pFirst
    .while xdi != NULL
      .if [xdi].NEO_TREE_ITEM.pFirst != NULL
        OCall xsi.OnSortChildren, TRUE, xdi
      .endif
      mov xdi, [xdi].NEO_TREE_ITEM.pNext
    .endw
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnStyleChanged
; Purpose:    Event procedure for WM_STYLECHANGED message. TVS_CHECKBOXES gives all items a check box.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnStyleChanged, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local dOldStyle:DWORD

  SetObject xsi
  .if wParam == GWL_STYLE
    m2m dOldStyle, [xsi].dStyle, eax
    mov xax, lParam
    mov eax, [xax].STYLESTRUCT.styleNew
    OCall xsi.TakeStyle, eax
    .if ([xsi].dStyle & TVS_CHECKBOXES) && !(dOldStyle & TVS_CHECKBOXES)
      mov xbx, [xsi].Root.pFirst
      .while xbx != NULL
        .if !([xbx].NEO_TREE_ITEM.dState & TVIS_STATEIMAGEMASK)
          or [xbx].NEO_TREE_ITEM.dState, 1000h
        .endif
        mov xbx, $OCall(xsi.GetNext, xbx, TRUE)
      .endw
    .endif
    OCall xsi.Changed
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.OnTimer
; Purpose:    Event procedure for WM_TIMER message. The time for a double click is over.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoTreeView.OnTimer, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if wParam == NTV_TIMER_EDIT
    invoke KillTimer, [xsi].hWnd, NTV_TIMER_EDIT
    .if [xsi].dCtlState & NEOS_FOCUSED
      OCall xsi.BeginEdit, [xsi].pSelected
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PaintButton
; Purpose:    Paint the button of a branch.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> NEO_TREE_BOXES.
;             Arg3: Color for a button on the selected area.
; Return:     Nothing.

Method NeoTreeView.PaintButton, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, pBoxes:PNEO_TREE_BOXES, dColor:COLORREF
  local Area:RECT

  SetObject xsi
  mov xbx, pBoxes
  CloneRect Area, [xbx].NEO_TREE_BOXES.Button, xax
  mov eax, [xbx].NEO_TREE_BOXES.Select.left
  .if SDWORD ptr eax >= Area.right                      ;Beside of it
    mov eax, NTC_TEXT
    .if [xsi].dCtlState & NEOS_DISABLED
      mov eax, NTC_TEXT_DISABLED
    .endif
    OCall xsi.GetColor, eax
    mov dColor, eax
    .if [xsi].dStyle & TVS_HASLINES
      ;The line stops before the arrow
      mov eax, Area.right
      sub eax, Area.left
      mov ecx, Area.bottom
      sub ecx, Area.top
      sub ecx, eax
      sar ecx, 1
      add Area.top, ecx
      sub Area.bottom, ecx
      mov ebx, $32($OCall(xsi.Scale, -3))
      GrowRect Area, ebx
      mov eax, [xsi].dClrBack
      .if eax == NEO_CLR_DEFAULT
        OCall xsi.GetColor, NTC_FACE
      .endif
      OCall xsi.FillBox, addr Area, 0, eax
    .endif
  .endif
  mov edi, NEO_ARROW_RIGHT
  mov xcx, pItem
  .if [xcx].NEO_TREE_ITEM.dState & TVIS_EXPANDED
    mov edi, NEO_ARROW_DOWN
  .endif
  OCall xsi.DrawArrow, addr Area, edi, dColor
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PaintItem
; Purpose:    Paint an item. The font is already selected in the Canvas.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TRUE = the parent wants NM_CUSTOMDRAW for the items.
; Return:     Nothing.

Method NeoTreeView.PaintItem, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, dCustom:DWORD
  local Boxes:NEO_TREE_BOXES, Draw:NMTVCUSTOMDRAW, dRowState:DWORD, dResult:DWORD, dRow:DWORD
  local dClrItem:COLORREF, dClrPaper:COLORREF, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  OCall xsi.GetBoxes, xbx, addr Boxes
  .if eax == FALSE
    ExitMethod
  .endif

  ;State
  mov dRow, $32($OCall(xsi.GetRow, xbx))
  xor edi, edi
  .if xbx == [xsi].pSelected
    or edi, NVR_SELECTED
  .endif
  mov eax, dRow
  inc eax
  .if ([xbx].dState & TVIS_DROPHILITED) || (eax == [xsi].dHotPart && [xsi].dPanning == FALSE)
    or edi, NVR_HOT
  .endif
  mov dRowState, edi

  ;Colors of the parent window
  mov eax, [xsi].dClrText
  .if eax == NEO_CLR_DEFAULT
    OCall xsi.GetColor, NTC_TEXT
  .endif
  mov dClrItem, eax
  m2z dResult
  mov dClrPaper, NEO_CLR_DEFAULT
  invoke SaveDC, [xsi].Canvas.hDC
  .if [xbx].dState & TVIS_BOLD
    OCall xsi.GetBoldFont
    mov xdx, xax
    invoke SelectObject, [xsi].Canvas.hDC, xdx
  .endif
  .if dCustom != FALSE
    invoke MemZero, addr Draw, sizeof(NMTVCUSTOMDRAW)
    CloneRect Draw.nmcd.rc, Boxes.Row, xax
    m2m Draw.nmcd.lItemlParam, [xbx].lParam, xax
    m2m Draw.iLevel, [xbx].dLevel, eax
    .if edi & NVR_SELECTED
      or Draw.nmcd.uItemState, CDIS_SELECTED
      .if [xsi].dCtlState & NEOS_FOCUSED
        or Draw.nmcd.uItemState, CDIS_FOCUS
      .endif
    .endif
    .if edi & NVR_HOT
      or Draw.nmcd.uItemState, CDIS_HOT
    .endif
    m2m Draw.clrText, dClrItem, eax
    m2m Draw.clrTextBk, dClrPaper, eax
    OCall xsi.SendDraw, addr Draw, CDDS_ITEMPREPAINT, xbx
    mov dResult, eax
    .if eax & CDRF_SKIPDEFAULT
      invoke RestoreDC, [xsi].Canvas.hDC, -1
      ExitMethod
    .endif
    m2m dClrItem, Draw.clrText, eax
    m2m dClrPaper, Draw.clrTextBk, eax
  .endif

  ;Background, lines and button
  invoke GdiFlush
  .if dClrPaper != NEO_CLR_DEFAULT && dClrPaper != CLR_NONE
    mov edi, dClrPaper
    or edi, 0FF000000h
    OCall [xsi].Canvas::PixelCanvas.FillArea, addr Boxes.Select, edi, PXC_OP_COPY
  .endif
  .if [xsi].dStyle & TVS_HASLINES
    OCall xsi.PaintLines, xbx, addr Boxes.Row
  .endif
  mov edi, $32($OCall(xsi.PaintBox, addr Boxes.Select, dRowState))
  .if !(dRowState & (NVR_SELECTED or NVR_HOT)) && !([xsi].dCtlState & NEOS_DISABLED)
    mov edi, dClrItem
  .endif
  mov eax, Boxes.Button.right
  .if eax != Boxes.Button.left
    OCall xsi.PaintButton, xbx, addr Boxes, edi
  .endif

  ;Check box and image
  mov eax, Boxes.Check.right
  .if eax != Boxes.Check.left
    mov eax, [xbx].dState
    and eax, TVIS_STATEIMAGEMASK
    shr eax, 12
    dec eax                                             ;0 = first state image
    mov dRow, eax
    .if [xsi].hImgState != 0
      inc dRow                                          ;The image 0 is not used by a tree
      OCall xsi.PaintImage, [xsi].hImgState, dRow, addr Boxes.Check, ILD_TRANSPARENT
    .else
      mov eax, dRowState
      .if !([xsi].dStyle & TVS_FULLROWSELECT) || ([xsi].dStyle & TVS_HASLINES)
        and eax, not NVR_SELECTED                       ;The box is not on the selected area
      .endif
      mov dRowState, eax
      OCall xsi.PaintCheck, addr Boxes.Check, dRow, dRowState
    .endif
  .endif
  .if [xsi].hImgNormal != 0
    OCall xsi.GetImage, xbx
    .if SDWORD ptr eax >= 0
      mov dRow, eax
      mov eax, [xbx].dState
      mov ecx, eax
      and eax, TVIS_OVERLAYMASK
      or eax, ILD_TRANSPARENT
      .if ecx & TVIS_CUT
        or eax, ILD_BLEND50
      .endif
      OCall xsi.PaintImage, [xsi].hImgNormal, dRow, addr Boxes.Icon, eax
    .endif
  .endif

  ;Text
  OCall xsi.GetText, xbx, addr cText
  invoke SetTextColor, [xsi].Canvas.hDC, edi
  invoke DrawText, [xsi].Canvas.hDC, addr cText, -1, addr Boxes.Text, \
                   DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_NOCLIP
  .if dResult & CDRF_NOTIFYPOSTPAINT
    OCall xsi.SendDraw, addr Draw, CDDS_ITEMPOSTPAINT, xbx
  .endif
  invoke RestoreDC, [xsi].Canvas.hDC, -1

  .if xbx == [xsi].pMark
    ;TVM_SETINSERTMARK
    CloneRect Boxes.Button, Boxes.Select, xax
    mov edi, $32($OCall(xsi.Scale, 2))
    .if [xsi].dMarkAfter != FALSE
      mov eax, Boxes.Row.bottom
      sub eax, edi
      mov Boxes.Button.top, eax
    .else
      mov eax, Boxes.Row.top
      add eax, edi
      mov Boxes.Button.bottom, eax
    .endif
    mov eax, [xsi].dClrMark
    .if eax == NEO_CLR_DEFAULT
      OCall xsi.GetColor, NTC_ACCENT
    .endif
    mov edi, eax
    invoke GdiFlush
    OCall xsi.FillBox, addr Boxes.Button, 0, edi
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PaintLines
; Purpose:    Paint the lines before an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> RECT of the row.
; Return:     Nothing.

Method NeoTreeView.PaintLines, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, pRow:PRECT
  local Line:RECT, sdX:SDWORD, sdPixel:SDWORD, sdIndent:SDWORD, sdMiddle:SDWORD, dClrLine:COLORREF

  SetObject xsi
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  mov sdIndent, $32($OCall(xsi.GetIndent))
  mov eax, [xsi].dClrLine
  .if eax == NEO_CLR_DEFAULT
    OCall xsi.GetColor, NTC_BORDER_DISABLED
  .endif
  mov dClrLine, eax
  mov xdi, pRow
  mov eax, [xdi].RECT.top
  add eax, [xdi].RECT.bottom
  sar eax, 1
  mov sdMiddle, eax

  ;Center of the last column of the indent
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  mov eax, [xbx].dLevel
  .if !([xsi].dStyle & TVS_LINESATROOT)
    dec eax
  .endif
  .if SDWORD ptr eax >= 0
    OCall xsi.Scale, NTV_LINE_START
    mov edi, eax
    mov eax, [xbx].dLevel
    .if !([xsi].dStyle & TVS_LINESATROOT)
      dec eax
    .endif
    imul eax, sdIndent
    mov ecx, sdIndent
    shr ecx, 1
    add eax, ecx
    add eax, edi
    add eax, [xsi].View.left
    sub eax, [xsi].sdLeft
    mov sdX, eax
    mov xdi, pRow

    ;Horizontal line and the upper half of the vertical one
    mov Line.left, eax
    mov ecx, sdIndent
    shr ecx, 1
    add eax, ecx
    mov Line.right, eax
    mov eax, sdMiddle
    mov Line.top, eax
    add eax, sdPixel
    mov Line.bottom, eax
    OCall xsi.FillBox, addr Line, 0, dClrLine
    mov eax, sdX
    add eax, sdPixel
    mov Line.right, eax
    lea xax, [xsi].Root
    .if [xbx].pPrev != NULL || [xbx].pParent != xax
      m2m Line.top, [xdi].RECT.top, eax
      OCall xsi.FillBox, addr Line, 0, dClrLine
    .endif

    ;Down to the next items with the same parent, for each level
    m2m Line.top, sdMiddle, eax
    .while TRUE
      .if [xbx].pNext != NULL
        m2m Line.bottom, [xdi].RECT.bottom, eax
        OCall xsi.FillBox, addr Line, 0, dClrLine
      .endif
      m2m Line.top, [xdi].RECT.top, eax
      mov xbx, [xbx].pParent
      lea xax, [xsi].Root
      .break .if xbx == xax
      .if [xbx].dLevel == 0
        .break .if !([xsi].dStyle & TVS_LINESATROOT)
      .endif
      mov eax, sdIndent
      sub Line.left, eax
      sub Line.right, eax
    .endw
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PaintRows
; Purpose:    Paint the visible items.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.PaintRows, uses xbx xdi xsi
  local Draw:NMTVCUSTOMDRAW, dResult:DWORD, dLast:DWORD

  SetObject xsi
  invoke MemZero, addr Draw, sizeof(NMTVCUSTOMDRAW)
  CloneRect Draw.nmcd.rc, [xsi].View, xax
  OCall xsi.SendDraw, addr Draw, CDDS_PREPAINT, NULL
  mov dResult, eax
  .if !(eax & CDRF_SKIPDEFAULT)
    OCall xsi.GetPageRows
    add eax, [xsi].dTopRow
    inc eax
    mov dLast, eax
    mov ebx, [xsi].dTopRow
    .while ebx <= dLast
      OCall xsi.ItemAtRow, ebx
      .break .if xax == NULL
      mov xdi, xax
      mov eax, dResult
      and eax, CDRF_NOTIFYITEMDRAW
      OCall xsi.PaintItem, xdi, eax
      inc ebx
    .endw
    invoke GdiFlush
    .if dResult & CDRF_NOTIFYPOSTPAINT
      CloneRect Draw.nmcd.rc, [xsi].View, xax
      OCall xsi.SendDraw, addr Draw, CDDS_POSTPAINT, NULL
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PartAt
; Purpose:    Return the part at a position. The free area is the part after the last row.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Row + 1, or NEO_PART_NONE outside of the rows.

Method NeoTreeView.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local dHit:DWORD

  SetObject xsi
  OCall xsi.FindPlace, sdX, sdY, addr dHit
  .if xax != NULL
    mov eax, [xax].NEO_TREE_ITEM.dRow
    inc eax
  .elseif dHit == TVHT_NOWHERE
    mov eax, [xsi].Rows.dCount
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PartCancel
; Purpose:    The mouse was taken away.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.PartCancel
  SetObject xcx
  mov [xcx].dPanning, FALSE
  mov [xcx].dPressMode, NTP_NONE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PartDrag
; Purpose:    A finger scrolls, the mouse drags an item.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoTreeView.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsTouchInput
  .if eax != FALSE
    OCall xsi.PanMove, sdX, sdY
  .elseif [xsi].dPressMode != NTP_DRAG && [xsi].dPressMode != NTP_BUTTON && [xsi].pPressItem != NULL
    OCall xsi.IsDragged, sdX, sdY, 4
    .if eax != FALSE && ([xsi].dPressFlags & (TVHT_ONITEMICON or TVHT_ONITEMLABEL))
      mov [xsi].dPressMode, NTP_DRAG
      .if !([xsi].dStyle & TVS_DISABLEDRAGDROP)
        OCall xsi.NotifyItem, TVN_BEGINDRAG, 0, NULL, [xsi].pPressItem
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PartPress
; Purpose:    A mouse button or finger was pressed. A finger selects when it is lifted.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoTreeView.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.PanStart, sdX, sdY
  invoke KillTimer, [xsi].hWnd, NTV_TIMER_EDIT
  mov [xsi].pPressItem, $OCall(xsi.FindPlace, sdX, sdY, addr [xsi].dPressFlags)
  mov [xsi].dPressMode, NTP_NONE
  OCall xsi.IsTouchInput
  .if eax == FALSE
    OCall xsi.PressItem
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PartRelease
; Purpose:    The mouse button or finger was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if it is still on the part.
; Return:     Nothing.

Method NeoTreeView.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  local hView:HWND

  SetObject xsi
  m2m hView, [xsi].hWnd, xax
  .if [xsi].dPanning != FALSE
    mov [xsi].dPanning, FALSE
    OCall xsi.Invalidate
  .elseif dInside != FALSE && [xsi].dPressMode != NTP_DRAG
    OCall xsi.IsTouchInput
    .if eax != FALSE
      OCall xsi.PressItem
    .endif
    mov ebx, [xsi].dPressMode
    .if ebx == NTP_BUTTON
      mov [xsi].dClickPart, NEO_PART_NONE               ;Each click opens or closes it
      OCall xsi.SendNotify, NULL, NM_CLICK              ;Last call, it can destroy the object
      ExitMethod
    .endif
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      invoke KillTimer, hView, NTV_TIMER_EDIT
      OCall xsi.SendNotify, NULL, NM_DBLCLK
      .if eax == 0
        invoke IsWindow, hView
        .if eax != FALSE && [xsi].pPressItem != NULL && \
            ([xsi].dPressFlags & (TVHT_ONITEMICON or TVHT_ONITEMLABEL))
          OCall xsi.Expand, [xsi].pPressItem, TVE_TOGGLE, TRUE
        .endif
      .endif
    .else
      .if ebx == NTP_EDIT && ([xsi].dStyle & TVS_EDITLABELS)
        invoke GetDoubleClickTime
        invoke SetTimer, hView, NTV_TIMER_EDIT, eax, NULL
      .endif
      OCall xsi.SendNotify, NULL, NM_CLICK              ;Last call, it can destroy the object
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PressItem
; Purpose:    Open, check or select the item of the last PartPress.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.PressItem, uses xbx xsi
  SetObject xsi
  mov xbx, [xsi].pPressItem
  .if xbx != NULL
    mov eax, [xsi].dPressFlags
    .if eax == TVHT_ONITEMBUTTON
      mov [xsi].dPressMode, NTP_BUTTON
      OCall xsi.Expand, xbx, TVE_TOGGLE, TRUE
    .elseif eax == TVHT_ONITEMSTATEICON && ([xsi].dStyle & TVS_CHECKBOXES)
      mov [xsi].dPressMode, NTP_BUTTON
      OCall xsi.ToggleCheck, xbx
    .elseif (eax & (TVHT_ONITEMICON or TVHT_ONITEMLABEL or TVHT_ONITEMSTATEICON)) || \
            ([xsi].dStyle & TVS_FULLROWSELECT)
      .if xbx == [xsi].pSelected && [xsi].dHadFocus != 0 && eax == TVHT_ONITEMLABEL
        mov [xsi].dPressMode, NTP_EDIT                  ;Second slow click
      .endif
      OCall xsi.SelectUser, xbx, TVC_BYMOUSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.PutItem
; Purpose:    Copy the values of a TVITEMEX to an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> TVITEMEX.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.PutItem, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, pSource:POINTER
  SetObject xsi
  mov xbx, pItem
  mov xdi, pSource
  assume xbx:ptr NEO_TREE_ITEM, xdi:ptr TVITEMEX
  .if [xdi].mask_ & TVIF_IMAGE
    m2m [xbx].sdImage, [xdi].iImage, eax
  .endif
  .if [xdi].mask_ & TVIF_SELECTEDIMAGE
    m2m [xbx].sdSelImage, [xdi].iSelectedImage, eax
  .endif
  .if [xdi].mask_ & TVIF_EXPANDEDIMAGE
    m2m [xbx].sdExpImage, [xdi].iExpandedImage, eax
  .endif
  .if [xdi].mask_ & TVIF_PARAM
    m2m [xbx].lParam, [xdi].lParam, xax
  .endif
  .if [xdi].mask_ & TVIF_CHILDREN
    m2m [xbx].sdChildren, [xdi].cChildren, eax
  .endif
  .if [xdi].mask_ & TVIF_TEXT
    OCall xsi.SetItemText, xbx, [xdi].pszText
  .endif
  .if [xdi].mask_ & TVIF_STATE
    mov eax, [xdi].stateMask
    and eax, not TVIS_SELECTED                          ;Only by TVM_SELECTITEM
    OCall xsi.SetState, xbx, [xdi].state, eax
  .endif
  assume xbx:NOTHING, xdi:NOTHING
  OCall xsi.Invalidate
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Scrolled
; Purpose:    Remember the first visible item.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.Scrolled
  local pTop:POINTER

  SetObject xcx
  OCall xcx.ItemAtRow, [xcx].dTopRow
  mov pTop, xax
  SetObject xcx
  m2m [xcx].pTopItem, pTop, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.SearchText
; Purpose:    Select the next visible item that starts with a text.
; Arguments:  Arg1: -> Text.
;             Arg2: TRUE = start after the selected item, FALSE = with it.
; Return:     Nothing.

Method NeoTreeView.SearchText, uses xbx xdi xsi, pText:PSTRING, dNext:DWORD
  local dLength:DWORD, pItem:POINTER, cText[NEO_TEXT_MAX]:CHR

  SetObject xsi
  mov dLength, $32($invoke(StrLength, pText))
  mov ebx, $32($OCall(xsi.GetRow, [xsi].pSelected))
  .if ebx != -1 && dNext == FALSE
    dec ebx
  .endif
  mov edi, [xsi].Rows.dCount
  .while edi != 0
    dec edi
    inc ebx
    .if ebx >= [xsi].Rows.dCount
      xor ebx, ebx
    .endif
    mov pItem, $OCall(xsi.ItemAtRow, ebx)
    OCall xsi.GetText, pItem, addr cText
    invoke StrCIComp, addr cText, pText, dLength
    .if eax == 0
      OCall xsi.SelectUser, pItem, TVC_BYKEYBOARD
      .break
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Select
; Purpose:    Select an item. The parent window is asked first.
; Arguments:  Arg1: -> NEO_TREE_ITEM or NULL.
;             Arg2: TVC_xxx.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.Select, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, dCause:DWORD
  local dRow:DWORD, dFocused:DWORD

  SetObject xsi
  mov xbx, pItem
  mov xdi, [xsi].pSelected
  .if xbx != xdi
    OCall xsi.NotifyItem, TVN_SELCHANGING, dCause, xdi, xbx
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov xdi, [xsi].pSelected                            ;The parent can delete items
    .if xdi != NULL
      and [xdi].NEO_TREE_ITEM.dState, not TVIS_SELECTED
    .endif
    mov [xsi].pSelected, xbx
    .if xbx != NULL
      or [xbx].NEO_TREE_ITEM.dState, TVIS_SELECTED
    .endif
    OCall xsi.Invalidate
    .if xbx != NULL
      OCall xsi.ShowItem, xbx
      invoke NotifyWinEvent, EVENT_OBJECT_SELECTION, [xsi].hWnd, OBJID_CLIENT, 0
      OCall xsi.GetRow, xbx
      inc eax
      mov ecx, [xsi].dCtlState
      and ecx, NEOS_FOCUSED
      mov dRow, eax
      mov dFocused, ecx
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, dRow, dFocused
    .endif
    OCall xsi.NotifyItem, TVN_SELCHANGED, dCause, xdi, xbx
  .elseif xbx != NULL
    OCall xsi.ShowItem, xbx
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.SelectUser
; Purpose:    The user selects an item. TVS_SINGLEEXPAND opens it and closes the previous one.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TVC_xxx.
; Return:     Nothing.

Method NeoTreeView.SelectUser, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, dCause:DWORD
  SetObject xsi
  mov xbx, pItem
  mov xdi, [xsi].pSelected
  OCall xsi.Select, xbx, dCause
  .if eax != FALSE && xbx != xdi && ([xsi].dStyle & TVS_SINGLEEXPAND)
    OCall xsi.NotifyItem, TVN_SINGLEEXPAND, 0, xdi, xbx
    mov dCause, eax
    .if xdi != NULL && !(eax & TVNRET_SKIPOLD)
      OCall xsi.IsBelow, xbx, xdi
      .if eax == FALSE
        ;Close the branch of the previous item, up to the common parent
        .while xdi != NULL
          mov xax, [xdi].NEO_TREE_ITEM.pParent
          mov pItem, xax
          .break .if xax == NULL
          OCall xsi.IsBelow, xbx, xdi
          .break .if eax != FALSE || xbx == xdi
          OCall xsi.Expand, xdi, TVE_COLLAPSE, TRUE
          mov xdi, pItem
        .endw
      .endif
    .endif
    .if !(dCause & TVNRET_SKIPNEW)
      OCall xsi.Expand, xbx, TVE_EXPAND, TRUE
      OCall xsi.ShowItem, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.SendDraw
; Purpose:    Send NM_CUSTOMDRAW to the parent window.
; Arguments:  Arg1: -> NMTVCUSTOMDRAW.
;             Arg2: CDDS_xxx.
;             Arg3: -> NEO_TREE_ITEM or NULL.
; Return:     eax = CDRF_xxx.

Method NeoTreeView.SendDraw,, pDraw:POINTER, dStage:DWORD, pItem:PNEO_TREE_ITEM
  SetObject xcx
  mov xdx, pDraw
  m2m [xdx].NMTVCUSTOMDRAW.nmcd.hdc, [xcx].Canvas.hDC, xax
  m2m [xdx].NMTVCUSTOMDRAW.nmcd.dwDrawStage, dStage, eax
  mov xax, pItem
  mov [xdx].NMTVCUSTOMDRAW.nmcd.dwItemSpec, xax
  OCall xcx.SendNotify, pDraw, NM_CUSTOMDRAW
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.SetItemText
; Purpose:    Set the text of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> Text, NULL or LPSTR_TEXTCALLBACK.
; Return:     Nothing.

Method NeoTreeView.SetItemText, uses xbx xsi, pItem:PNEO_TREE_ITEM, pText:PSTRING
  SetObject xsi
  mov xbx, pItem
  .if [xbx].NEO_TREE_ITEM.pText != LPSTR_TEXTCALLBACK
    invoke StrDispose, [xbx].NEO_TREE_ITEM.pText
  .endif
  mov xax, pText
  .if xax != NULL && xax != LPSTR_TEXTCALLBACK
    invoke StrNew, xax
  .endif
  mov [xbx].NEO_TREE_ITEM.pText, xax
  m2z [xbx].NEO_TREE_ITEM.dStamp                        ;Measure again
  OCall xsi.Changed
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.SetState
; Purpose:    Change state bits of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: TVIS_xxx, new values.
;             Arg3: TVIS_xxx, bits to change.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.SetState, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, dNewState:DWORD, dMask:DWORD
  local Info:NMTVITEMCHANGE

  SetObject xsi
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  mov edi, dMask
  not edi
  and edi, [xbx].dState
  mov eax, dNewState
  and eax, dMask
  or edi, eax
  .if edi != [xbx].dState
    mov Info.uChanged, TVIF_STATE
    mov Info.hItem, xbx
    mov Info.uStateNew, edi
    m2m Info.uStateOld, [xbx].dState, eax
    m2m Info.lParam, [xbx].lParam, xax
    OCall xsi.SendNotify, addr Info, TVN_ITEMCHANGING
    .if eax != FALSE
      xor eax, eax
      ExitMethod
    .endif
    mov eax, [xbx].dState
    mov [xbx].dState, edi
    xor eax, edi
    .if eax & TVIS_BOLD
      m2z [xbx].dStamp                                  ;Another width
    .endif
    .if eax & (TVIS_BOLD or TVIS_EXPANDED)
      OCall xsi.Changed
    .endif
    OCall xsi.Invalidate
    OCall xsi.SendNotify, addr Info, TVN_ITEMCHANGED
  .endif
  assume xbx:NOTHING
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.ShowItem
; Purpose:    Open the parents of an item and scroll until it is visible.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     Nothing.

Method NeoTreeView.ShowItem, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM
  local Boxes:NEO_TREE_BOXES

  SetObject xsi
  mov xbx, pItem
  mov xdi, [xbx].NEO_TREE_ITEM.pParent
  lea xax, [xsi].Root
  .while xdi != NULL && xdi != xax
    .if !([xdi].NEO_TREE_ITEM.dState & TVIS_EXPANDED)
      OCall xsi.Expand, xdi, TVE_EXPAND, FALSE
    .endif
    mov xdi, [xdi].NEO_TREE_ITEM.pParent
    lea xax, [xsi].Root
  .endw
  OCall xsi.GetRow, xbx
  .if eax != -1
    mov edi, eax
    OCall xsi.ShowRow, edi
    .if [xsi].sdBarHeight != 0
      ;The begin of the text is more important than the end
      OCall xsi.GetBoxes, xbx, addr Boxes
      mov edi, [xsi].sdLeft
      mov eax, Boxes.Text.right
      sub eax, [xsi].View.right
      .if SDWORD ptr eax > 0
        add edi, eax
        sub Boxes.Text.left, eax
      .endif
      mov eax, Boxes.Text.left
      sub eax, [xsi].View.left
      .if SDWORD ptr eax < 40
        lea edi, [edi + eax - 40]
      .endif
      OCall xsi.SetLeft, edi
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.SortChildren
; Purpose:    Sort the children of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
;             Arg2: -> PNeoCompareProc.
;             Arg3: Parameter for the comparison.
; Return:     eax = TRUE if succeeded.

Method NeoTreeView.SortChildren, uses xbx xdi xsi, pItem:PNEO_TREE_ITEM, pCompare:POINTER, pParam:POINTER
  local pArray:POINTER, dNumber:DWORD

  SetObject xsi
  mov xbx, pItem
  xor eax, eax
  mov xdx, [xbx].NEO_TREE_ITEM.pFirst
  .while xdx != NULL
    inc eax
    mov xdx, [xdx].NEO_TREE_ITEM.pNext
  .endw
  .if eax > 1
    mov dNumber, eax
    shl eax, $Log2(sizeof(POINTER))
    MemAlloc eax
    .if xax == NULL
      ExitMethod
    .endif
    mov pArray, xax
    mov xdi, xax
    mov xdx, [xbx].NEO_TREE_ITEM.pFirst
    .while xdx != NULL
      mov [xdi], xdx
      add xdi, sizeof(POINTER)
      mov xdx, [xdx].NEO_TREE_ITEM.pNext
    .endw
    DCall NULL::NeoScrollView.SortItems, pArray, dNumber, pCompare, pParam
    ;Link them again
    m2z [xbx].NEO_TREE_ITEM.pFirst
    m2z [xbx].NEO_TREE_ITEM.pLast
    mov xdi, pArray
    .while dNumber != 0
      mov xax, [xbx].NEO_TREE_ITEM.pLast
      mov xdx, [xdi]
      mov pItem, xax
      OCall xsi.Link, xdx, xbx, pItem
      add xdi, sizeof(POINTER)
      dec dNumber
    .endw
    MemFree pArray
    OCall xsi.Changed
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.TakeStyle
; Purpose:    Use the bits of a window style.
; Arguments:  Arg1: Style.
; Return:     Nothing.

Method NeoTreeView.TakeStyle,, dNewStyle:DWORD
  SetObject xcx
  mov eax, dNewStyle
  mov [xcx].dStyle, eax
  m2z [xcx].dNoBars
  .if eax & TVS_NOSCROLL
    mov [xcx].dNoBars, NVB_NOVERT or NVB_NOHORZ
  .elseif eax & TVS_NOHSCROLL
    mov [xcx].dNoBars, NVB_NOHORZ
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.ToggleCheck
; Purpose:    Change the check box of an item.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     Nothing.

Method NeoTreeView.ToggleCheck, uses xsi, pItem:PNEO_TREE_ITEM
  SetObject xsi
  mov xcx, pItem
  mov eax, 2000h                                        ;State image 2 = checked
  .if [xcx].NEO_TREE_ITEM.dState & 2000h
    mov eax, 1000h
  .endif
  OCall xsi.SetState, pItem, eax, TVIS_STATEIMAGEMASK
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Unlink
; Purpose:    Take an item out of the tree.
; Arguments:  Arg1: -> NEO_TREE_ITEM.
; Return:     Nothing.

Method NeoTreeView.Unlink, uses xbx, pItem:PNEO_TREE_ITEM
  mov xbx, pItem
  assume xbx:ptr NEO_TREE_ITEM
  mov xax, [xbx].pPrev
  mov xdx, [xbx].pNext
  mov xcx, [xbx].pParent
  .if xax == NULL
    mov [xcx].NEO_TREE_ITEM.pFirst, xdx
  .else
    mov [xax].NEO_TREE_ITEM.pNext, xdx
  .endif
  .if xdx == NULL
    mov [xcx].NEO_TREE_ITEM.pLast, xax
  .else
    mov [xdx].NEO_TREE_ITEM.pPrev, xax
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoTreeView.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoTreeViewClass, $MethodAddr(NeoTreeView.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoTreeView.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoTreeView.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoTreeViewID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
