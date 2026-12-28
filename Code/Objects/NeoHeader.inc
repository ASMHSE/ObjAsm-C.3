; ==================================================================================================
; Title:      NeoHeader.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoHeader objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoHeaderClass, "OAC_NeoHeader"
else
  externdef szNeoHeaderClass:CHR                            ;Defined in the object library
endif

DEF_NEOHEADER         textequ <DEF_NEOCONTROL>

NEO_HEADER_DIVIDER    equ   10000h                      ;Bit of a part: right border of the item

NEO_HEADER_ITEM struct
  lParam      LPARAM    ?                               ;Value of the application
  sdWidth     SDWORD    ?
  dFormat     DWORD     ?                               ;HDF_xxx
  dOrder      DWORD     ?                               ;Position, 0 = left
  sdImage     SDWORD    ?
  cText       CHR       260 dup(?)
NEO_HEADER_ITEM ends
PNEO_HEADER_ITEM typedef ptr NEO_HEADER_ITEM

;What the mouse does (NeoHeader.dDragMode)
NHD_NONE              equ   0
NHD_PRESSED           equ   1                           ;It is pressed on an item
NHD_WIDTH             equ   2                           ;It changes the width
NHD_ORDER             equ   3                           ;It moves the item

; --------------------------------------------------------------------------------------------------
; Object:     NeoHeader
; Purpose:    Implement a header with columns, alone or above a list.
; Notes:      - Messages and notifications like the header of Windows, SysHeader32: HDM_xxx, HDN_xxx, HDITEM.
;             - Styles: HDS_BUTTONS (click), HDS_DRAGDROP (move the items), HDS_NOSIZING.
;             - Formats: HDF_LEFT, HDF_CENTER, HDF_RIGHT, HDF_IMAGE, HDF_BITMAP_ON_RIGHT, HDF_SORTUP,
;               HDF_SORTDOWN, HDF_CHECKBOX, HDF_SPLITBUTTON, HDF_FIXEDWIDTH.
;             - Not supported: filter bar, HDI_BITMAP, HDF_OWNERDRAW, the overflow button.
;             - The width of the items changes with the DPI of the monitor.
;             - Part n of the control is item n - 1.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoHeader", HDS_BUTTONS, x, y, w, h

Object NeoHeader, NeoHeaderID, NeoControl
  RedefineMethod    Done
  RedefineMethod    OnCreate,         WPARAM, LPARAM
  RedefineMethod    OnDpiParent,      WPARAM, LPARAM
  VirtualMethod     GetItem,          DWORD
  VirtualMethod     GetIndex,         DWORD
  VirtualMethod     GetItemRect,      DWORD, PRECT
  VirtualMethod     GetTotalWidth
  VirtualMethod     SetOffset,        SDWORD
  RedefineMethod    GetIdealSize,     PPOINT
  RedefineMethod    GetAccess,        PNEO_ACCESS_INFO
  RedefineMethod    DoAccess,         DWORD, SDWORD
  VirtualMethod     Notify,           DWORD, DWORD, DWORD, POINTER
  VirtualMethod     SetWidth,         DWORD, SDWORD
  VirtualMethod     SetOrder,         DWORD, DWORD
  VirtualMethod     FindItem,         SDWORD, SDWORD, PDWORD
  VirtualMethod     IsFixed,          DWORD
  RedefineMethod    PartAt,           SDWORD, SDWORD
  RedefineMethod    PartPress,        DWORD, SDWORD, SDWORD
  RedefineMethod    PartDrag,         SDWORD, SDWORD
  RedefineMethod    PartCancel
  RedefineMethod    PartRelease,      DWORD, DWORD
  RedefineMethod    Paint,            PRECT
  VirtualMethod     PaintItem,        DWORD, PRECT
  VirtualMethod     PutItem,          PNEO_HEADER_ITEM, POINTER
  StaticMethod      Startup
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualEvent      OnSetCursor,    WM_SETCURSOR
  VirtualEvent      OnGetItemCount, HDM_GETITEMCOUNT
  VirtualEvent      OnInsertItem,   HDM_INSERTITEM
  VirtualEvent      OnDeleteItem,   HDM_DELETEITEM
  VirtualEvent      OnGetItem,      HDM_GETITEM
  VirtualEvent      OnSetItem,      HDM_SETITEM
  VirtualEvent      OnLayout,       HDM_LAYOUT
  VirtualEvent      OnHitTest,      HDM_HITTEST
  VirtualEvent      OnGetItemRect,  HDM_GETITEMRECT
  VirtualEvent      OnGetDropRect,  HDM_GETITEMDROPDOWNRECT
  VirtualEvent      OnSetImageList, HDM_SETIMAGELIST
  VirtualEvent      OnGetImageList, HDM_GETIMAGELIST
  VirtualEvent      OnOrderToIndex, HDM_ORDERTOINDEX
  VirtualEvent      OnGetOrder,     HDM_GETORDERARRAY
  VirtualEvent      OnSetOrder,     HDM_SETORDERARRAY
  VirtualEvent      OnSetHotDivider,HDM_SETHOTDIVIDER
  VirtualEvent      OnGetFocused,   HDM_GETFOCUSEDITEM
  VirtualEvent      OnSetFocused,   HDM_SETFOCUSEDITEM
  VirtualEvent      OnRButtonUp,    WM_RBUTTONUP

  Embed             Items,          DataCollection      ;NEO_HEADER_ITEM
  DefineVariable    hImages,        HIMAGELIST, 0
  DefineVariable    sdOffset,       SDWORD,     0       ;First visible pixel
  DefineVariable    dDragMode,      DWORD,      NHD_NONE;NHD_xxx
  DefineVariable    sdDragX,        SDWORD,     0       ;Position at the start of a movement
  DefineVariable    sdDragWidth,    SDWORD,     0       ;Width at the start
  DefineVariable    dDivider,       DWORD,      -1      ;Marked position between the items
  DefineVariable    dFocusItem,     DWORD,      0       ;HDM_SETFOCUSEDITEM

  RedefineVariable  pClassName,     offset szNeoHeaderClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_HEADER_MOUSE      equ   28                          ;Smallest height
NEO_HEADER_TOUCH      equ   44
NEO_HEADER_PADDING    equ   8                           ;Space beside the text
NEO_HEADER_CHECK      equ   18                          ;Size of a check box
NEO_HEADER_ARROW      equ   16                          ;Space for the sort arrow
NEO_HEADER_DROP       equ   24                          ;Width of the drop-down button
NEO_HEADER_GRIP       equ   5                           ;Half width of a divider for the mouse
NEO_HEADER_GRIP_TOUCH equ   12

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.DoAccess
; Purpose:    Do what a screen reader requests.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Part.
; Return:     eax = NAR_xxx.

Method NeoHeader.DoAccess, uses xbx xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  mov ebx, sdValue
  dec ebx
  .if dAction == NAX_INVOKE && ebx < [xsi].Items.dCount && ([xsi].dStyle & HDS_BUTTONS)
    OCall xsi.Notify, HDN_ITEMCLICK, ebx, 0, NULL       ;Last call, it can destroy the object
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoHeader.Done, uses xsi
  SetObject xsi
  OCall [xsi].Items::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.FindItem
; Purpose:    Find out what is at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
;             Arg3: -> DWORD that receives HHT_xxx.
; Return:     eax = Index or -1.

Method NeoHeader.FindItem, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD, pFlags:PDWORD
  local Rct:RECT, sdGrip:SDWORD, dResult:DWORD, dHit:DWORD, sdRight:SDWORD

  SetObject xsi
  mov dResult, -1
  mov dHit, HHT_NOWHERE
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov eax, sdX
  mov ecx, sdY
  .if SDWORD ptr ecx < 0
    mov dHit, HHT_ABOVE
  .elseif SDWORD ptr ecx >= Rct.bottom
    mov dHit, HHT_BELOW
  .elseif SDWORD ptr eax < 0
    mov dHit, HHT_TOLEFT
  .elseif SDWORD ptr eax >= Rct.right
    mov dHit, HHT_TORIGHT
  .else
    OCall xsi.IsTouchInput
    mov ecx, NEO_HEADER_GRIP
    .if eax != FALSE
      mov ecx, NEO_HEADER_GRIP_TOUCH
    .endif
    mov eax, ecx
    mov sdGrip, $32($OCall(xsi.Scale, eax))
    xor edi, edi                                        ;Position from left to right
    .while edi < [xsi].Items.dCount
      mov ebx, $32($OCall(xsi.GetIndex, edi))
      .if ebx != -1
        OCall xsi.GetItemRect, ebx, addr Rct
        mov eax, sdX
        mov ecx, Rct.right
        mov sdRight, ecx
        .if SDWORD ptr eax >= Rct.left && SDWORD ptr eax < Rct.right && dHit == HHT_NOWHERE
          mov dResult, ebx
          mov dHit, HHT_ONHEADER
        .endif
        ;The divider belongs to the item on its left side. An item with a width of zero is on the right
        ;half of the divider
        mov edx, sdRight
        sub edx, sdGrip
        mov ecx, Rct.right
        .if ecx == Rct.left
          mov edx, ecx
        .endif
        add ecx, sdGrip
        .if SDWORD ptr eax >= edx && SDWORD ptr eax < ecx
          OCall xsi.IsFixed, ebx
          .if eax == FALSE
            mov dResult, ebx
            mov dHit, HHT_ONDIVIDER
            mov eax, Rct.right
            .if eax == Rct.left
              mov dHit, HHT_ONDIVOPEN
            .endif
          .endif
        .endif
      .endif
      inc edi
    .endw
    .if dHit == HHT_ONHEADER
      OCall xsi.GetItem, dResult
      mov ebx, [xax].NEO_HEADER_ITEM.dFormat
      OCall xsi.GetItemRect, dResult, addr Rct
      .if ebx & HDF_SPLITBUTTON
        OCall xsi.Scale, NEO_HEADER_DROP
        mov ecx, Rct.right
        sub ecx, eax
        .if SDWORD ptr ecx <= sdX
          mov dHit, HHT_ONDROPDOWN
        .endif
      .endif
      .if ebx & HDF_CHECKBOX
        OCall xsi.Scale, NEO_HEADER_PADDING + NEO_HEADER_CHECK
        add eax, Rct.left
        .if SDWORD ptr eax > sdX
          mov dHit, HHT_ONITEMSTATEICON
        .endif
      .endif
    .endif
  .endif
  mov xcx, pFlags
  m2m DWORD ptr [xcx], dHit, eax
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.GetAccess
; Purpose:    Describe the control or an item for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO.
; Return:     Nothing.

Method NeoHeader.GetAccess, uses xbx xdi xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  assume xbx:ptr NEO_ACCESS_INFO
  ACall xsi.GetAccess, xbx
  m2m [xbx].dParts, [xsi].Items.dCount, eax
  mov edi, [xbx].dPart
  .if edi == 0
    mov [xbx].dType, UIA_HeaderControlTypeId
    mov [xbx].dPatterns, NAP_PARTS
    or [xbx].dFlags, NAF_NOSELECT or NAF_HORIZONTAL
  .else
    dec edi
    mov [xbx].dType, UIA_HeaderItemControlTypeId
    .ifBitSet [xsi].dStyle, HDS_BUTTONS
      mov [xbx].dPatterns, NAP_INVOKE
    .endif
    OCall xsi.GetItemRect, edi, addr [xbx].Bounds
    OCall xsi.GetItem, edi
    .if xax != NULL
      lea xdx, [xax].NEO_HEADER_ITEM.cText
      mov xdi, xdx
      DCall NULL::NeoControl.CopyAccessText, [xbx].pName, xdi
    .endif
  .endif
  assume xbx:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.GetIdealSize
; Purpose:    Return the width of all items and the height.
; Arguments:  Arg1: -> POINT that receives width and height in pixels.
; Return:     Nothing.

Method NeoHeader.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  local hDC:HDC, hPrevFont:HFONT, TM:TEXTMETRIC

  SetObject xsi
  mov xdi, pSize
  mov hDC, $invoke(GetDC, [xsi].hWnd)
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, hDC, xax)
  invoke GetTextMetrics, hDC, addr TM
  invoke SelectObject, hDC, hPrevFont
  invoke ReleaseDC, [xsi].hWnd, hDC
  mov ebx, NEO_HEADER_MOUSE
  mov xcx, [xsi].pTheme
  .ifBitSet [xcx].$Obj(NeoTheme).dState, NTS_TOUCH
    mov ebx, NEO_HEADER_TOUCH
  .endif
  mov ebx, $32($OCall(xsi.Scale, ebx))
  OCall xsi.Scale, 8
  add eax, TM.tmHeight
  uMax eax, ebx, eax
  mov [xdi].POINT.y, eax
  OCall xsi.GetTotalWidth
  mov [xdi].POINT.x, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.GetIndex
; Purpose:    Return the index of the item at a position.
; Arguments:  Arg1: Position, 0 = left.
; Return:     eax = Index or -1.

Method NeoHeader.GetIndex, uses xbx xsi, dOrder:DWORD
  SetObject xsi
  xor ebx, ebx
  .while ebx < [xsi].Items.dCount
    OCall xsi.GetItem, ebx
    mov ecx, [xax].NEO_HEADER_ITEM.dOrder
    .if ecx == dOrder
      mov eax, ebx
      ExitMethod
    .endif
    inc ebx
  .endw
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.GetItem
; Purpose:    Return an item.
; Arguments:  Arg1: Index.
; Return:     xax -> NEO_HEADER_ITEM or NULL if the index is wrong.

Method NeoHeader.GetItem,, dIndex:DWORD
  SetObject xcx
  mov edx, dIndex
  xor eax, eax
  .if edx < [xcx].Items.dCount
    OCall [xcx].Items::DataCollection.ItemAt, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.GetItemRect
; Purpose:    Return the area of an item.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, client coordinates.
; Return:     eax = TRUE if the index is right.

Method NeoHeader.GetItemRect, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local dOrder:DWORD, sdWidth:SDWORD

  SetObject xsi
  mov xbx, pRect
  invoke GetClientRect, [xsi].hWnd, xbx
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    m2m dOrder, [xax].NEO_HEADER_ITEM.dOrder, ecx
    m2m sdWidth, [xax].NEO_HEADER_ITEM.sdWidth, ecx
    mov eax, [xsi].sdOffset
    neg eax
    mov [xbx].RECT.left, eax
    xor edi, edi
    .while edi < [xsi].Items.dCount
      OCall xsi.GetItem, edi
      mov ecx, [xax].NEO_HEADER_ITEM.dOrder
      .if ecx < dOrder
        mov ecx, [xax].NEO_HEADER_ITEM.sdWidth
        add [xbx].RECT.left, ecx
      .endif
      inc edi
    .endw
    mov eax, [xbx].RECT.left
    add eax, sdWidth
    mov [xbx].RECT.right, eax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.GetTotalWidth
; Purpose:    Return the width of all items.
; Arguments:  None.
; Return:     eax = Width in pixels.

Method NeoHeader.GetTotalWidth, uses xbx xdi xsi
  SetObject xsi
  xor ebx, ebx
  xor edi, edi
  .while edi < [xsi].Items.dCount
    OCall xsi.GetItem, edi
    add ebx, [xax].NEO_HEADER_ITEM.sdWidth
    inc edi
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.IsFixed
; Purpose:    Find out if the user can not change the width of an item.
; Arguments:  Arg1: Index.
; Return:     eax = TRUE if the width is fixed.

Method NeoHeader.IsFixed, uses xsi, dIndex:DWORD
  SetObject xsi
  mov eax, TRUE
  .ifBitClr [xsi].dStyle, HDS_NOSIZING
    OCall xsi.GetItem, dIndex
    .if xax != NULL
      mov eax, [xax].NEO_HEADER_ITEM.dFormat
      and eax, HDF_FIXEDWIDTH
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.Notify
; Purpose:    Send WM_NOTIFY with NMHEADER to the parent.
; Arguments:  Arg1: HDN_xxx.
;             Arg2: Index.
;             Arg3: Mouse button, 0 = left.
;             Arg4: -> HDITEM or NULL.
; Return:     eax = Result of the parent.

Method NeoHeader.Notify,, dCode:DWORD, dIndex:DWORD, dButton:DWORD, pItem:POINTER
  local Header:NMHEADER

  SetObject xcx
  m2m Header.iItem, dIndex, eax
  m2m Header.iButton, dButton, eax
  m2m Header.pitem, pItem, xax
  OCall xcx.SendNotify, addr Header, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHeader.OnCreate, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].Items::DataCollection.Init, xsi, 16, 16, COL_MAX_CAPACITY
  ACall xsi.OnCreate, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnDeleteItem
; Purpose:    Event procedure for HDM_DELETEITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnDeleteItem, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetItem, DWORD ptr wParam
  .if xax != NULL
    OCall xsi.SetOrder, DWORD ptr wParam, -1            ;To the end
    OCall [xsi].Items::DataCollection.DisposeAt, DWORD ptr wParam
    OCall xsi.Invalidate
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnDpiParent
; Purpose:    Event procedure for WM_DPICHANGED_AFTERPARENT message. The columns grow too.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHeader.OnDpiParent, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local pItem:POINTER

  SetObject xsi
  mov ebx, [xsi].dDpi
  ACall xsi.OnDpiParent, wParam, lParam
  xor edi, edi
  .while edi < [xsi].Items.dCount
    OCall xsi.GetItem, edi
    mov pItem, xax
    invoke MulDiv, [xax].NEO_HEADER_ITEM.sdWidth, [xsi].dDpi, ebx
    mov xcx, pItem
    mov [xcx].NEO_HEADER_ITEM.sdWidth, eax
    inc edi
  .endw
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetDropRect
; Purpose:    Event procedure for HDM_GETITEMDROPDOWNRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnGetDropRect, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetItemRect, DWORD ptr wParam, lParam
  .if eax != FALSE
    OCall xsi.Scale, NEO_HEADER_DROP
    mov xcx, lParam
    mov edx, [xcx].RECT.right
    sub edx, eax
    mov [xcx].RECT.left, edx
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetFocused
; Purpose:    Event procedure for HDM_GETFOCUSEDITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index.

Method NeoHeader.OnGetFocused,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dFocusItem
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetImageList
; Purpose:    Event procedure for HDM_GETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Image list HANDLE.

Method NeoHeader.OnGetImageList,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov xax, [xcx].hImages
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetItem
; Purpose:    Event procedure for HDM_GETITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnGetItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dLength:DWORD

  SetObject xsi
  OCall xsi.GetItem, DWORD ptr wParam
  .if xax != NULL
    mov xbx, xax
    mov xdi, lParam
    assume xbx:ptr NEO_HEADER_ITEM, xdi:ptr HDITEM
    .if [xdi].mask_ & HDI_WIDTH
      m2m [xdi].cxy, [xbx].sdWidth, eax
    .endif
    .if [xdi].mask_ & HDI_FORMAT
      m2m [xdi].fmt, [xbx].dFormat, eax
    .endif
    .if [xdi].mask_ & HDI_LPARAM
      m2m [xdi].lParam, [xbx].lParam, xax
    .endif
    .if [xdi].mask_ & HDI_IMAGE
      m2m [xdi].iImage, [xbx].sdImage, eax
    .endif
    .if [xdi].mask_ & HDI_ORDER
      m2m [xdi].iOrder, [xbx].dOrder, eax
    .endif
    .if [xdi].mask_ & HDI_BITMAP
      m2z [xdi].hbm
    .endif
    .if ([xdi].mask_ & HDI_TEXT) && [xdi].pszText != NULL && [xdi].cchTextMax > 0
      mov eax, [xdi].cchTextMax
      dec eax
      mov dLength, eax
      invoke StrCCopy, [xdi].pszText, addr [xbx].cText, dLength
    .endif
    assume xbx:NOTHING, xdi:NOTHING
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetItemCount
; Purpose:    Event procedure for HDM_GETITEMCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items.

Method NeoHeader.OnGetItemCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Items.dCount
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetItemRect
; Purpose:    Event procedure for HDM_GETITEMRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnGetItemRect,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetItemRect, DWORD ptr wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnGetOrder
; Purpose:    Event procedure for HDM_GETORDERARRAY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoHeader.OnGetOrder, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xdi, lParam
  xor ebx, ebx
  .while ebx < DWORD ptr wParam
    .break .if ebx >= [xsi].Items.dCount
    OCall xsi.GetIndex, ebx
    mov [xdi + sizeof(DWORD)*xbx], eax
    inc ebx
  .endw
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnHitTest
; Purpose:    Event procedure for HDM_HITTEST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoHeader.OnHitTest, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  OCall xsi.FindItem, [xbx].HDHITTESTINFO.pt.x, [xbx].HDHITTESTINFO.pt.y, \
                     addr [xbx].HDHITTESTINFO.flags
  mov [xbx].HDHITTESTINFO.iItem, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnInsertItem
; Purpose:    Event procedure for HDM_INSERTITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoHeader.OnInsertItem, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  MemAlloc sizeof(NEO_HEADER_ITEM), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    OCall xsi.PutItem, xbx, lParam
    mov eax, DWORD ptr wParam
    uMin eax, [xsi].Items.dCount, edi
    mov eax, [xsi].Items.dCount                         ;Behind the others, SetOrder moves it
    mov [xbx].NEO_HEADER_ITEM.dOrder, eax
    OCall [xsi].Items::DataCollection.InsertAt, edi, xbx
    mov xcx, lParam
    mov ebx, edi
    .if [xcx].HDITEM.mask_ & HDI_ORDER
      mov ebx, [xcx].HDITEM.iOrder
    .endif
    OCall xsi.SetOrder, edi, ebx
    OCall xsi.Invalidate
    DCall NULL::NeoAccess.NotifyParts, [xsi].hWnd, 0, FALSE
    mov eax, edi
  .else
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnLayout
; Purpose:    Event procedure for HDM_LAYOUT message. Place the header at the top of an area.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnLayout, uses xbx xdi, wParam:WPARAM, lParam:LPARAM
  local IdealSize:POINT

  SetObject xcx
  OCall xcx.GetIdealSize, addr IdealSize
  mov xbx, lParam
  mov xdi, [xbx].HDLAYOUT.pwpos
  mov xbx, [xbx].HDLAYOUT.prc
  .if xbx != NULL && xdi != NULL
    m2z [xdi].WINDOWPOS.hwndInsertAfter
    mov [xdi].WINDOWPOS.flags, SWP_NOZORDER or SWP_NOACTIVATE
    m2m [xdi].WINDOWPOS.x, [xbx].RECT.left, eax
    m2m [xdi].WINDOWPOS.y, [xbx].RECT.top, eax
    mov eax, [xbx].RECT.right
    sub eax, [xbx].RECT.left
    mov [xdi].WINDOWPOS.cx_, eax
    mov eax, IdealSize.y
    mov [xdi].WINDOWPOS.cy, eax
    add [xbx].RECT.top, eax
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnOrderToIndex
; Purpose:    Event procedure for HDM_ORDERTOINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or -1.

Method NeoHeader.OnOrderToIndex,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.GetIndex, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnRButtonUp
; Purpose:    Event procedure for WM_RBUTTONUP message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoHeader.OnRButtonUp, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.SendNotify, NULL, NM_RCLICK
  .if eax == 0
    OCall xsi.DefProc, WM_RBUTTONUP, wParam, lParam     ;WM_CONTEXTMENU for the parent
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message. Show the arrows for a width.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor is set.

Method NeoHeader.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  .if lParam.DOUBLEWORD.LoWrd == HTCLIENT && !([xsi].dCtlState & NEOS_DISABLED)
    invoke GetCursorPos, addr Pnt
    invoke ScreenToClient, [xsi].hWnd, addr Pnt
    OCall xsi.PartAt, Pnt.x, Pnt.y
    .if (eax & NEO_HEADER_DIVIDER) || [xsi].dDragMode == NHD_WIDTH
      invoke LoadCursor, 0, IDC_SIZEWE
      invoke SetCursor, xax
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnSetFocused
; Purpose:    Event procedure for HDM_SETFOCUSEDITEM message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnSetFocused,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr lParam
  .if eax < [xcx].Items.dCount
    mov [xcx].dFocusItem, eax
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnSetHotDivider
; Purpose:    Event procedure for HDM_SETHOTDIVIDER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of the marked divider or -1.

Method NeoHeader.OnSetHotDivider, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, dHit:DWORD, Rct:RECT

  SetObject xsi
  mov ebx, DWORD ptr lParam
  .if wParam != FALSE                                   ;Position of the mouse
    PntS2Pnt Pnt, lParam
    OCall xsi.FindItem, Pnt.x, Pnt.y, addr dHit
    mov ebx, eax
    .if eax != -1
      OCall xsi.GetItemRect, ebx, addr Rct
      OCall xsi.GetItem, ebx
      mov ebx, [xax].NEO_HEADER_ITEM.dOrder
      mov eax, Rct.left
      add eax, Rct.right
      sar eax, 1
      .if SDWORD ptr eax < Pnt.x
        inc ebx
      .endif
    .endif
  .endif
  mov [xsi].dDivider, ebx
  OCall xsi.Invalidate
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnSetImageList
; Purpose:    Event procedure for HDM_SETIMAGELIST message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Previous image list HANDLE.

Method NeoHeader.OnSetImageList, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, [xsi].hImages
  .if wParam == 0                                       ;HDSIL_NORMAL
    m2m [xsi].hImages, lParam, xax
    OCall xsi.Invalidate
  .endif
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnSetItem
; Purpose:    Event procedure for HDM_SETITEM message. The parent is asked first.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnSetItem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.GetItem, DWORD ptr wParam
  .if xax != NULL
    mov xbx, xax
    OCall xsi.Notify, HDN_ITEMCHANGING, DWORD ptr wParam, 0, lParam
    .if eax != FALSE
      xor eax, eax
    .else
      OCall xsi.PutItem, xbx, lParam
      mov xcx, lParam
      .if [xcx].HDITEM.mask_ & HDI_ORDER
        mov eax, [xcx].HDITEM.iOrder
        mov ebx, eax
        OCall xsi.SetOrder, DWORD ptr wParam, ebx
      .endif
      OCall xsi.Invalidate
      OCall xsi.Notify, HDN_ITEMCHANGED, DWORD ptr wParam, 0, lParam
      mov eax, TRUE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.OnSetOrder
; Purpose:    Event procedure for HDM_SETORDERARRAY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.

Method NeoHeader.OnSetOrder, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax == [xsi].Items.dCount
    mov xdi, lParam
    xor ebx, ebx
    .while ebx < [xsi].Items.dCount                     ;From left to right
      mov eax, [xdi + sizeof(DWORD)*xbx]
      mov edx, eax
      OCall xsi.SetOrder, edx, ebx
      inc ebx
    .endw
    OCall xsi.Invalidate
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.Paint
; Purpose:    Paint the header.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoHeader.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, hPrevFont:HFONT, sdPixel:SDWORD, Mark:RECT

  SetObject xsi
  mov xbx, pRect
  mov sdPixel, $32($OCall(xsi.Scale, 1))
  OCall xsi.GetColor, NTC_FACE
  OCall xsi.FillBox, xbx, 0, eax
  OCall xsi.OnGetFont, 0, 0
  mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
  invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
  xor edi, edi
  .while edi < [xsi].Items.dCount
    OCall xsi.GetItemRect, edi, addr Rct
    mov eax, Rct.right
    .if SDWORD ptr eax > Rct.left && SDWORD ptr eax > 0
      mov eax, Rct.left
      .if SDWORD ptr eax < [xbx].RECT.right
        OCall xsi.PaintItem, edi, addr Rct
      .endif
    .endif
    inc edi
  .endw
  invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
  invoke GdiFlush

  ;Line to the rows
  CloneRect Rct, RECT ptr [xbx], xax
  mov eax, Rct.bottom
  sub eax, sdPixel
  mov Rct.top, eax
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Rct, 0, eax

  ;New position of a moved item, or HDM_SETHOTDIVIDER
  mov eax, [xsi].dDivider
  .if eax != -1
    mov ebx, eax
    m2z Mark.left
    .if ebx < [xsi].Items.dCount
      mov ebx, $32($OCall(xsi.GetIndex, ebx))
      OCall xsi.GetItemRect, ebx, addr Mark
    .else
      OCall xsi.GetTotalWidth
      sub eax, [xsi].sdOffset
      mov Mark.left, eax
    .endif
    mov xbx, pRect
    m2m Mark.top, [xbx].RECT.top, eax
    m2m Mark.bottom, [xbx].RECT.bottom, eax
    mov eax, sdPixel
    sub Mark.left, eax
    lea eax, [eax + 2*eax]
    add eax, Mark.left
    mov Mark.right, eax
    OCall xsi.GetColor, NTC_ACCENT
    OCall xsi.FillBox, addr Mark, 0, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PaintItem
; Purpose:    Paint an item. The font is already selected in the Canvas.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT.
; Return:     Nothing.

Method NeoHeader.PaintItem, uses xbx xdi xsi, dIndex:DWORD, pRect:PRECT
  local Rct:RECT, Box:RECT, Inner:RECT, dClrText:DWORD, dFormat:DWORD
  local sdWidth:SDWORD, sdHeight:SDWORD, sdY:SDWORD, dFlags:DWORD

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.GetItem, dIndex
  mov xbx, xax
  m2m dFormat, [xbx].NEO_HEADER_ITEM.dFormat, eax

  ;Background
  mov edi, NTC_FACE
  mov dClrText, NTC_TEXT
  mov ecx, dIndex
  inc ecx
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
  .elseif [xsi].dDragMode == NHD_ORDER
    .if ecx == [xsi].dPressedPart
      mov edi, NTC_FACE_PRESSED
      mov dClrText, NTC_TEXT_PRESSED
    .endif
  .elseif ecx == [xsi].dHotPart && ([xsi].dStyle & HDS_BUTTONS)
    mov edi, NTC_FACE_HOT
    mov dClrText, NTC_TEXT_HOT
    .if ecx == [xsi].dPressedPart
      mov edi, NTC_FACE_PRESSED
      mov dClrText, NTC_TEXT_PRESSED
    .endif
  .endif
  invoke GdiFlush
  .if edi != NTC_FACE
    OCall xsi.GetColor, edi
    OCall xsi.FillBox, addr Rct, 0, eax
  .endif
  mov xdx, [xsi].pTheme
  .ifBitSet [xdx].$Obj(NeoTheme).dState, NTS_EDGES
    OCall xsi.GetColor, NTC_BUTTON
    OCall xsi.FillBox, addr Rct, 0, eax
    mov ebx, NEO_EDGE_RAISED
    .if edi == NTC_FACE_PRESSED
      mov ebx, NEO_EDGE_SUNKEN
    .endif
    OCall xsi.PaintEdge, addr Rct, ebx
    OCall xsi.GetItem, dIndex
    mov xbx, xax
  .endif
  OCall xsi.GetColor, dClrText
  mov dClrText, eax
  invoke SetTextColor, [xsi].Canvas.hDC, dClrText

  ;Line on the right side
  CloneRect Box, Rct, xax
  OCall xsi.Scale, 1
  mov ecx, Box.right
  sub ecx, eax
  mov Box.left, ecx
  OCall xsi.Scale, 5
  add Box.top, eax
  sub Box.bottom, eax
  OCall xsi.GetColor, NTC_BORDER_DISABLED
  OCall xsi.FillBox, addr Box, 0, eax

  OCall xsi.Scale, NEO_HEADER_PADDING
  add Rct.left, eax
  sub Rct.right, eax

  .if dFormat & HDF_SPLITBUTTON
    CloneRect Box, Rct, xax
    OCall xsi.Scale, NEO_HEADER_DROP - NEO_HEADER_PADDING
    mov ecx, Box.right
    sub ecx, eax
    .if SDWORD ptr ecx > Rct.left
      mov Rct.right, ecx
      mov Box.left, ecx
      OCall xsi.DrawArrow, addr Box, NEO_ARROW_DOWN, dClrText
    .endif
  .endif
  .if dFormat & (HDF_SORTUP or HDF_SORTDOWN)
    CloneRect Box, Rct, xax
    OCall xsi.Scale, NEO_HEADER_ARROW
    mov ecx, Box.right
    sub ecx, eax
    .if SDWORD ptr ecx >= Rct.left
      mov Rct.right, ecx
      mov Box.left, ecx
      mov edi, NEO_ARROW_UP
      .if dFormat & HDF_SORTDOWN
        mov edi, NEO_ARROW_DOWN
      .endif
      OCall xsi.DrawArrow, addr Box, edi, dClrText
    .endif
  .endif
  .if dFormat & HDF_CHECKBOX
    CloneRect Box, Rct, xax
    mov edi, $32($OCall(xsi.Scale, NEO_HEADER_CHECK))
    mov eax, Box.top
    add eax, Box.bottom
    sub eax, edi
    sar eax, 1
    mov Box.top, eax
    add eax, edi
    mov Box.bottom, eax
    mov eax, Box.left
    add eax, edi
    mov Box.right, eax
    .if SDWORD ptr eax <= Rct.right
      mov Rct.left, eax
      OCall xsi.Scale, 4
      add Rct.left, eax
      CloneRect Inner, Box, xax
      mov ebx, $32($OCall(xsi.Scale, -1))
      GrowRect Inner, ebx
      mov edi, $32($OCall(xsi.Scale, NEO_RADIUS - 1))
      .if dFormat & HDF_CHECKED
        OCall xsi.GetColor, NTC_ACCENT
        OCall xsi.FillBox, addr Box, edi, eax
        OCall xsi.GetColor, NTC_ACCENT_TEXT
        OCall xsi.DrawCheckMark, addr Box, BST_CHECKED, eax
      .else
        OCall xsi.GetColor, NTC_BORDER
        OCall xsi.FillBox, addr Box, edi, eax
        add edi, ebx
        OCall xsi.GetColor, NTC_FACE
        OCall xsi.FillBox, addr Inner, edi, eax
      .endif
    .endif
    OCall xsi.GetItem, dIndex
    mov xbx, xax
  .endif
  .if (dFormat & HDF_IMAGE) && [xsi].hImages != 0
    invoke ImageList_GetIconSize, [xsi].hImages, addr sdWidth, addr sdHeight
    mov eax, Rct.left
    add eax, sdWidth
    .if SDWORD ptr eax <= Rct.right
      mov eax, Rct.top
      add eax, Rct.bottom
      sub eax, sdHeight
      sar eax, 1
      mov sdY, eax
      mov edi, Rct.left
      .if dFormat & HDF_BITMAP_ON_RIGHT
        mov edi, Rct.right
        sub edi, sdWidth
        mov Rct.right, edi
        OCall xsi.Scale, 6
        sub Rct.right, eax
      .else
        OCall xsi.Scale, 6
        add eax, sdWidth
        add Rct.left, eax
      .endif
      invoke GdiFlush
      invoke ImageList_Draw, [xsi].hImages, [xbx].NEO_HEADER_ITEM.sdImage, [xsi].Canvas.hDC, \
                             edi, sdY, ILD_TRANSPARENT
      invoke GdiFlush
    .endif
  .endif

  mov eax, Rct.right
  .if SDWORD ptr eax > Rct.left
    mov dFlags, DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
    mov eax, dFormat
    and eax, HDF_JUSTIFYMASK
    .if eax == HDF_RIGHT
      or dFlags, DT_RIGHT
    .elseif eax == HDF_CENTER
      or dFlags, DT_CENTER
    .endif
    invoke DrawText, [xsi].Canvas.hDC, addr [xbx].NEO_HEADER_ITEM.cText, -1, addr Rct, dFlags
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = Index + 1, with NEO_HEADER_DIVIDER for its right border, or NEO_PART_NONE.

Method NeoHeader.PartAt, uses xsi, sdX:SDWORD, sdY:SDWORD
  local dHit:DWORD

  SetObject xsi
  OCall xsi.FindItem, sdX, sdY, addr dHit
  inc eax
  .if eax != 0 && (dHit & (HHT_ONDIVIDER or HHT_ONDIVOPEN))
    or eax, NEO_HEADER_DIVIDER
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PartCancel
; Purpose:    The mouse was taken away.
; Arguments:  None.
; Return:     Nothing.

Method NeoHeader.PartCancel
  SetObject xcx
  mov [xcx].dDragMode, NHD_NONE
  mov [xcx].dDivider, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PartDrag
; Purpose:    Change a width or move an item.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoHeader.PartDrag, uses xbx xdi xsi, sdX:SDWORD, sdY:SDWORD
  local Item:HDITEM, Rct:RECT

  SetObject xsi
  mov ebx, [xsi].dPressedPart
  and ebx, 0FFFFh
  dec ebx
  .if [xsi].dDragMode == NHD_WIDTH
    mov edi, [xsi].sdDragWidth
    add edi, sdX
    sub edi, [xsi].sdDragX
    sMax edi, 0, edi
    invoke MemZero, addr Item, sizeof(HDITEM)
    mov Item.mask_, HDI_WIDTH
    mov Item.cxy, edi
    OCall xsi.Notify, HDN_TRACK, ebx, 0, addr Item
    .if eax == FALSE
      OCall xsi.SetWidth, ebx, edi
    .endif
  .elseif [xsi].dDragMode == NHD_PRESSED
    .if ([xsi].dStyle & HDS_DRAGDROP) && [xsi].Items.dCount > 1
      mov eax, sdX
      sub eax, [xsi].sdDragX
      cdq
      xor eax, edx
      sub eax, edx
      mov edi, eax
      OCall xsi.Scale, 6
      .if edi >= eax
        invoke MemZero, addr Item, sizeof(HDITEM)
        mov Item.mask_, HDI_ORDER
        OCall xsi.GetItem, ebx
        m2m Item.iOrder, [xax].NEO_HEADER_ITEM.dOrder, ecx
        OCall xsi.Notify, HDN_BEGINDRAG, ebx, 0, addr Item
        .if eax == FALSE
          mov [xsi].dDragMode, NHD_ORDER
        .endif
      .endif
    .endif
  .endif
  .if [xsi].dDragMode == NHD_ORDER
    ;The new position is the number of items with the center on the left side of the mouse
    xor edi, edi
    xor ebx, ebx
    .while ebx < [xsi].Items.dCount
      OCall xsi.GetItemRect, ebx, addr Rct
      mov eax, Rct.left
      add eax, Rct.right
      sar eax, 1
      .if SDWORD ptr eax < sdX
        inc edi
      .endif
      inc ebx
    .endw
    .if edi != [xsi].dDivider
      mov [xsi].dDivider, edi
      OCall xsi.Invalidate
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PartPress
; Purpose:    A mouse button or finger was pressed.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoHeader.PartPress, uses xbx xdi xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  local Item:HDITEM

  SetObject xsi
  ;The list of the header gets the keyboard
  mov xbx, $invoke(GetParent, [xsi].hWnd)
  invoke GetWindowLongPtr, xbx, GWL_STYLE
  .if eax & WS_TABSTOP
    invoke SetFocus, xbx
  .endif
  m2m [xsi].sdDragX, sdX, eax
  mov [xsi].dDragMode, NHD_NONE
  mov ebx, dPart
  and ebx, 0FFFFh
  dec ebx
  .if dPart & NEO_HEADER_DIVIDER
    OCall xsi.IsDoubleClick, dPart
    .if eax != FALSE
      OCall xsi.Notify, HDN_DIVIDERDBLCLICK, ebx, 0, NULL
    .else
      OCall xsi.GetItem, ebx
      m2m [xsi].sdDragWidth, [xax].NEO_HEADER_ITEM.sdWidth, ecx
      invoke MemZero, addr Item, sizeof(HDITEM)
      mov Item.mask_, HDI_WIDTH
      m2m Item.cxy, [xsi].sdDragWidth, eax
      OCall xsi.Notify, HDN_BEGINTRACK, ebx, 0, addr Item
      .if eax == FALSE
        mov [xsi].dDragMode, NHD_WIDTH
      .endif
    .endif
  .else
    mov [xsi].dDragMode, NHD_PRESSED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PartRelease
; Purpose:    The mouse button or finger was released.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if it is still on the part.
; Return:     Nothing.

Method NeoHeader.PartRelease, uses xbx xdi xsi, dPart:DWORD, dInside:DWORD
  local Item:HDITEM, dMode:DWORD, dHit:DWORD

  SetObject xsi
  m2m dMode, [xsi].dDragMode, eax
  mov [xsi].dDragMode, NHD_NONE
  mov ebx, dPart
  and ebx, 0FFFFh
  dec ebx
  invoke MemZero, addr Item, sizeof(HDITEM)
  OCall xsi.GetItem, ebx
  .if xax != NULL
    mov xdi, xax
    .if dMode == NHD_WIDTH
      mov Item.mask_, HDI_WIDTH
      m2m Item.cxy, [xdi].NEO_HEADER_ITEM.sdWidth, eax
      OCall xsi.Notify, HDN_ENDTRACK, ebx, 0, addr Item
    .elseif dMode == NHD_ORDER
      mov Item.mask_, HDI_ORDER
      mov eax, [xsi].dDivider
      .if eax > [xdi].NEO_HEADER_ITEM.dOrder            ;Position without this item
        dec eax
      .endif
      mov Item.iOrder, eax
      mov [xsi].dDivider, -1
      OCall xsi.Notify, HDN_ENDDRAG, ebx, 0, addr Item
      .if eax == FALSE
        mov eax, Item.iOrder
        .if eax != [xdi].NEO_HEADER_ITEM.dOrder
          OCall xsi.Notify, HDN_ITEMCHANGING, ebx, 0, addr Item
          .if eax == FALSE
            OCall xsi.SetOrder, ebx, Item.iOrder
            OCall xsi.Notify, HDN_ITEMCHANGED, ebx, 0, addr Item
          .endif
        .endif
      .endif
      OCall xsi.Invalidate
    .elseif dMode == NHD_PRESSED && dInside != FALSE
      OCall xsi.FindItem, [xsi].sdDragX, 0, addr dHit
      .if dHit == HHT_ONDROPDOWN
        OCall xsi.Notify, HDN_DROPDOWN, ebx, 0, NULL    ;Last call, it can destroy the object
      .elseif dHit == HHT_ONITEMSTATEICON
        xor [xdi].NEO_HEADER_ITEM.dFormat, HDF_CHECKED
        OCall xsi.Invalidate
        mov Item.mask_, HDI_FORMAT
        m2m Item.fmt, [xdi].NEO_HEADER_ITEM.dFormat, eax
        OCall xsi.Notify, HDN_ITEMSTATEICONCLICK, ebx, 0, addr Item
      .elseif [xsi].dStyle & HDS_BUTTONS
        OCall xsi.IsDoubleClick, dPart
        .if eax != FALSE
          OCall xsi.Notify, HDN_ITEMDBLCLICK, ebx, 0, NULL
        .endif
        OCall xsi.Notify, HDN_ITEMCLICK, ebx, 0, NULL   ;Last call, it can destroy the object
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.PutItem
; Purpose:    Copy the values of a HDITEM to an item.
; Arguments:  Arg1: -> NEO_HEADER_ITEM.
;             Arg2: -> HDITEM.
; Return:     Nothing.

Method NeoHeader.PutItem, uses xbx xdi, pItem:PNEO_HEADER_ITEM, pSource:POINTER
  mov xbx, pItem
  mov xdi, pSource
  assume xbx:ptr NEO_HEADER_ITEM, xdi:ptr HDITEM
  .if [xdi].mask_ & HDI_WIDTH
    sMax [xdi].cxy, 0, eax
    mov [xbx].sdWidth, eax
  .endif
  .if [xdi].mask_ & HDI_FORMAT
    m2m [xbx].dFormat, [xdi].fmt, eax
  .endif
  .if [xdi].mask_ & HDI_LPARAM
    m2m [xbx].lParam, [xdi].lParam, xax
  .endif
  .if [xdi].mask_ & HDI_IMAGE
    m2m [xbx].sdImage, [xdi].iImage, eax
  .endif
  .if ([xdi].mask_ & HDI_TEXT) && [xdi].pszText != NULL
    invoke StrCCopy, addr [xbx].cText, [xdi].pszText, 259
  .endif
  assume xbx:NOTHING, xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.SetOffset
; Purpose:    Scroll the items, e.g. together with a list.
; Arguments:  Arg1: First visible pixel.
; Return:     Nothing.

Method NeoHeader.SetOffset,, sdNewOffset:SDWORD
  SetObject xcx
  mov eax, sdNewOffset
  .if eax != [xcx].sdOffset
    mov [xcx].sdOffset, eax
    OCall xcx.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.SetOrder
; Purpose:    Move an item to another position.
; Arguments:  Arg1: Index.
;             Arg2: New position, 0 = left.
; Return:     Nothing.

Method NeoHeader.SetOrder, uses xbx xdi xsi, dIndex:DWORD, dNewOrder:DWORD
  SetObject xsi
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov edi, [xax].NEO_HEADER_ITEM.dOrder               ;Previous position
    mov ecx, [xsi].Items.dCount
    dec ecx
    uMin ecx, dNewOrder, ecx
    mov dNewOrder, ecx
    xor ebx, ebx
    .while ebx < [xsi].Items.dCount
      OCall xsi.GetItem, ebx
      mov ecx, [xax].NEO_HEADER_ITEM.dOrder
      .if ecx > edi                                     ;Take it out
        dec ecx
      .endif
      .if ecx >= dNewOrder                              ;Make room
        inc ecx
      .endif
      .if ebx == dIndex
        mov ecx, dNewOrder
      .endif
      mov [xax].NEO_HEADER_ITEM.dOrder, ecx
      inc ebx
    .endw
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.SetWidth
; Purpose:    Change the width of an item. The parent is asked first.
; Arguments:  Arg1: Index.
;             Arg2: New width.
; Return:     eax = TRUE if it was changed.

Method NeoHeader.SetWidth, uses xbx xsi, dIndex:DWORD, sdNewWidth:SDWORD
  local Item:HDITEM

  SetObject xsi
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov xbx, xax
    invoke MemZero, addr Item, sizeof(HDITEM)
    mov Item.mask_, HDI_WIDTH
    sMax sdNewWidth, 0, eax
    .if eax != [xbx].NEO_HEADER_ITEM.sdWidth
      mov Item.cxy, eax
      OCall xsi.Notify, HDN_ITEMCHANGING, dIndex, 0, addr Item
      .if eax == FALSE
        m2m [xbx].NEO_HEADER_ITEM.sdWidth, Item.cxy, eax
        OCall xsi.Invalidate
        OCall xsi.Notify, HDN_ITEMCHANGED, dIndex, 0, addr Item
      .endif
    .endif
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoHeader.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoHeaderClass, $MethodAddr(NeoHeader.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoHeader.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoHeader.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoHeaderID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
