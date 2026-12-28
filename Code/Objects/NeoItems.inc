; ==================================================================================================
; Title:      NeoItems.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoItems objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


NEO_NOITEM            equ   -1                          ;No item, same as LB_ERR

NEO_ITEM struct                                         ;The text follows this structure
  xData       XWORD     ?                               ;Value of the application
  sdPos       SDWORD    ?                               ;For the control, e.g. position of a tab
  sdSize      SDWORD    ?
  dState      DWORD     ?                               ;For the control, e.g. NDTI_xxx
  dExtra      DWORD     ?                               ;For the control, e.g. image of a tab
NEO_ITEM ends                                           ;The text starts at a multiple of 8
PNEO_ITEM typedef ptr NEO_ITEM


; --------------------------------------------------------------------------------------------------
; Object:     NeoItems
; Purpose:    Implement what controls with a list of items have in common: items, selection and the
;             description for screen readers. Base of NeoList and NeoTab.
; Notes:      - The items are in a DataCollection, one memory block with NEO_ITEM and the text each.
;             - Part n of the control is item n - 1.
;             - Methods with an item index return NEO_NOITEM or NULL if the index is wrong.
;             - A descendant has to redefine GetItemRect, NotifyParent and Layout.
;             - SetCurSel is for the application, it doesn't notify the parent. Select is for the user.

Object NeoItems, NeoItemsID, NeoControl
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    OnCreate,       WPARAM, LPARAM

  VirtualMethod     DeleteItem,     DWORD
  VirtualMethod     GetItem,        DWORD
  VirtualMethod     GetItemRect,    DWORD, PRECT
  VirtualMethod     InsertItem,     DWORD, PSTRING, XWORD
  VirtualMethod     ItemsChanged
  VirtualMethod     NotifyParent
  VirtualMethod     ResetItems
  VirtualMethod     Select,         DWORD
  VirtualMethod     SetCurSel,      DWORD
  VirtualMethod     SetItemText,    DWORD, PSTRING
  VirtualMethod     ShowItem,       DWORD

  Embed             Items,          DataCollection      ;NEO_ITEM
  DefineVariable    dCurSel,        DWORD,      NEO_NOITEM
  DefineVariable    dItemType,      DWORD,      UIA_ListItemControlTypeId
  DefineVariable    dHostType,      DWORD,      UIA_ListControlTypeId
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.DeleteItem
; Purpose:    Delete an item.
; Arguments:  Arg1: Index.
; Return:     eax = Number of items, or NEO_NOITEM.

Method NeoItems.DeleteItem, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Items.dCount
    OCall [xsi].Items::DataCollection.DisposeAt, eax
    mov eax, [xsi].dCurSel
    .if eax != NEO_NOITEM
      .if eax == dIndex
        mov [xsi].dCurSel, NEO_NOITEM
      .elseif eax > dIndex
        dec [xsi].dCurSel
      .endif
    .endif
    OCall xsi.ItemsChanged
    mov eax, [xsi].Items.dCount
  .else
    mov eax, NEO_NOITEM
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoItems.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov ebx, sdValue
  dec ebx                                               ;Index of the item
  mov eax, NAR_INVALID
  .if ebx < [xsi].Items.dCount
    .if dAction == NAX_SELECT
      OCall xsi.Select, ebx                             ;Last call, it can destroy the object
      mov eax, NAR_OK
    .elseif dAction == NAX_SHOW
      OCall xsi.ShowItem, ebx
      mov eax, NAR_OK
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.Done
; Purpose:    Finalize the NeoItems object.
; Arguments:  None.
; Return:     Nothing.

Method NeoItems.Done, uses xsi
  SetObject xsi
  OCall [xsi].Items::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.GetAccess
; Purpose:    Describe the control or an item for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoItems.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  .if [xbx].dPart == 0 && [xbx].pName != NULL
    BitSet [xbx].dFlags, NAF_NAME
    OCall xsi.GetLabelName, [xbx].pName
  .endif
  m2m [xbx].dParts, [xsi].Items.dCount, eax
  mov edi, [xbx].dPart
  .if edi == 0
    m2m [xbx].dType, [xsi].dHostType, eax
    mov [xbx].dPatterns, NAP_PARTS
    mov eax, [xsi].dCurSel
    inc eax
    mov [xbx].sdValue, eax
    .if eax != 0
      BitClr [xbx].dFlags, NAF_FOCUSED                  ;The selected item has the focus
    .endif
  .else
    dec edi
    m2m [xbx].dType, [xsi].dItemType, eax
    mov [xbx].dPatterns, NAP_SELECT
    .if edi == [xsi].dCurSel
      mov [xbx].sdValue, BST_CHECKED
    .else
      BitClr [xbx].dFlags, NAF_FOCUSED
    .endif
    OCall xsi.GetItemRect, edi, addr [xbx].Bounds
    .if eax == FALSE
      BitSet [xbx].dFlags, NAF_OFFSCREEN
    .endif
    .if [xbx].pName != NULL
      OCall xsi.GetItem, edi
      .if xax != NULL
        add xax, sizeof(NEO_ITEM)
        if TARGET_STR_TYPE eq STR_TYPE_WIDE
          invoke StrCCopyW, [xbx].pName, xax, 255
        else
          mov xdi, xax
          invoke MultiByteToWideChar, CP_ACP, 0, xdi, -1, [xbx].pName, 255
          mov xax, [xbx].pName
          mov CHRW ptr [xax + 255*sizeof(CHRW)], 0
        endif
      .endif
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.GetItem
; Purpose:    Return an item. Its text is at xax + sizeof(NEO_ITEM).
; Arguments:  Arg1: Index.
; Return:     xax -> NEO_ITEM or NULL.

Method NeoItems.GetItem,, dIndex:DWORD
  SetObject xcx
  mov edx, dIndex
  xor eax, eax
  .if edx < [xcx].Items.dCount
    OCall [xcx].Items::DataCollection.ItemAt, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.GetItemRect
; Purpose:    Return the visible area of an item.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the item is visible.

Method NeoItems.GetItemRect,, dIndex:DWORD, pRect:PRECT
  invoke MemZero, pRect, sizeof(RECT)
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.InsertItem
; Purpose:    Insert an item. The text is copied.
; Arguments:  Arg1: Index. A wrong index, e.g. NEO_NOITEM, appends the item.
;             Arg2: -> Text or NULL.
;             Arg3: Value of the application.
; Return:     eax = Index of the new item, or NEO_NOITEM.

Method NeoItems.InsertItem, uses xbx xdi xsi, dIndex:DWORD, pText:PSTRING, xData:XWORD
  SetObject xsi
  mov edi, sizeof(NEO_ITEM) + sizeof(CHR)
  .if pText != NULL
    invoke StrSize, pText
    add edi, eax
  .endif
  MemAlloc edi, MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    m2m [xbx].NEO_ITEM.xData, xData, xax
    .if pText != NULL
      invoke StrCopy, addr [xbx + sizeof(NEO_ITEM)], pText
    .endif
    mov edi, dIndex
    .if edi > [xsi].Items.dCount
      mov edi, [xsi].Items.dCount
    .endif
    OCall [xsi].Items::DataCollection.InsertAt, edi, xbx
    mov eax, [xsi].dCurSel
    .if eax != NEO_NOITEM && eax >= edi
      inc [xsi].dCurSel
    .endif
    OCall xsi.ItemsChanged
    mov eax, edi
  .else
    mov eax, NEO_NOITEM
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.ItemsChanged
; Purpose:    Arrange and paint the control after its items have changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoItems.ItemsChanged, uses xsi
  SetObject xsi
  OCall xsi.Layout
  OCall xsi.Invalidate
  DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.NotifyParent
; Purpose:    Tell the parent that the user has selected another item.
; Arguments:  None.
; Return:     Nothing.

Method NeoItems.NotifyParent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoItems.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Items::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.ResetItems
; Purpose:    Delete all items.
; Arguments:  None.
; Return:     Nothing.

Method NeoItems.ResetItems, uses xsi
  SetObject xsi
  OCall [xsi].Items::DataCollection.DisposeAll
  mov [xsi].dCurSel, NEO_NOITEM
  OCall xsi.ItemsChanged
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.Select
; Purpose:    The user selects an item. The parent is notified if it is another one.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoItems.Select, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax < [xsi].Items.dCount
    .if eax != [xsi].dCurSel
      OCall xsi.SetCurSel, eax
      OCall xsi.NotifyParent                            ;Last call, it can destroy the object
    .else
      OCall xsi.ShowItem, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.SetCurSel
; Purpose:    Select an item and scroll it into the view. The parent is not notified.
; Arguments:  Arg1: Index. NEO_NOITEM = no selection.
; Return:     eax = Index of the selected item or NEO_NOITEM.

Method NeoItems.SetCurSel, uses xbx xsi, dIndex:DWORD
  SetObject xsi
  mov eax, dIndex
  .if eax >= [xsi].Items.dCount
    mov eax, NEO_NOITEM
  .endif
  .if eax != [xsi].dCurSel
    mov [xsi].dCurSel, eax
    OCall xsi.Invalidate
    .if [xsi].dCurSel != NEO_NOITEM
      OCall xsi.ShowItem, [xsi].dCurSel
      invoke NotifyWinEvent, EVENT_OBJECT_SELECTION, [xsi].hWnd, OBJID_CLIENT, 0
      mov ebx, [xsi].dCurSel
      inc ebx                                           ;Part
      mov eax, [xsi].dCtlState
      and eax, NEOS_FOCUSED
      DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, ebx, eax
    .endif
  .elseif eax != NEO_NOITEM
    OCall xsi.ShowItem, eax
  .endif
  mov eax, [xsi].dCurSel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.SetItemText
; Purpose:    Change the text of an item.
; Arguments:  Arg1: Index.
;             Arg2: -> Text or NULL.
; Return:     eax = TRUE if succeeded.


Method NeoItems.SetItemText, uses xbx xdi xsi, dIndex:DWORD, pText:PSTRING
  SetObject xsi
  mov xdi, $OCall(xsi.GetItem, dIndex)
  .if xax != NULL
    mov ebx, sizeof(NEO_ITEM) + sizeof(CHR)
    .if pText != NULL
      invoke StrSize, pText
      add ebx, eax
    .endif
    MemAlloc ebx, MEM_INIT_ZERO
    .if xax != NULL
      mov xbx, xax
      invoke MemClone, xbx, xdi, sizeof(NEO_ITEM)
      .if pText != NULL
        invoke StrCopy, addr [xbx + sizeof(NEO_ITEM)], pText
      .endif
      OCall [xsi].Items::DataCollection.PutAt, dIndex, xbx
      MemFree xdi
      OCall xsi.ItemsChanged
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoItems.ShowItem
; Purpose:    Scroll an item into the view.
; Arguments:  Arg1: Index.
; Return:     Nothing.

Method NeoItems.ShowItem,, dIndex:DWORD
MethodEnd

endif
