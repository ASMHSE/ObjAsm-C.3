; ==================================================================================================
; Title:      NeoComboBox.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoComboBox objects.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoComboBoxClass, "OAC_NeoComboBox"
else
  externdef szNeoComboBoxClass:CHR                          ;Defined in the object library
endif

DEF_NEOCOMBOBOX       textequ <DEF_NEOCONTROL>

ifndef CB_SETCUEBANNER
  CB_SETCUEBANNER     equ   1703h
endif
ifndef CB_GETCUEBANNER
  CB_GETCUEBANNER     equ   1704h
endif
ifndef CB_GETMINVISIBLE
  CB_GETMINVISIBLE    equ   1702h
endif
ifndef CB_SETMINVISIBLE
  CB_SETMINVISIBLE    equ   1701h
endif


; --------------------------------------------------------------------------------------------------
; Object:     NeoDropList
; Purpose:    Implement the list of a NeoComboBox. The owner is the combo box.
; Notes:      - It selects when the mouse button is released and sends LBN_DBLCLK then.

Object NeoDropList, NeoDropListID, NeoList
  RedefineMethod    PaintImage,     DWORD, PRECT
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    PartRelease,    DWORD, DWORD
ObjectEnd


; --------------------------------------------------------------------------------------------------
; Object:     NeoComboBox
; Purpose:    Implement a field with a list that opens below it.
; Notes:      - It works like the combo box of Windows. Styles: CBS_DROPDOWN (text can be typed),
;               CBS_DROPDOWNLIST and CBS_SORT. CBS_SIMPLE and the owner draw styles don't exist.
;             - Messages: CB_ADDSTRING, CB_DELETESTRING, CB_FINDSTRING, CB_FINDSTRINGEXACT,
;               CB_GETCOUNT, CB_GETCURSEL, CB_GETDROPPEDCONTROLRECT, CB_GETDROPPEDSTATE,
;               CB_GETEDITSEL, CB_GETITEMDATA, CB_GETLBTEXT, CB_GETLBTEXTLEN, CB_INSERTSTRING,
;               CB_LIMITTEXT, CB_RESETCONTENT, CB_SELECTSTRING, CB_SETCUEBANNER, CB_SETCURSEL,
;               CB_SETDROPPEDWIDTH, CB_SETEDITSEL, CB_SETITEMDATA, CB_SETMINVISIBLE (largest number of
;               visible items, 10 at the beginning), CB_SHOWDROPDOWN, CB_GETITEMHEIGHT,
;               CB_SETITEMHEIGHT, CB_GETTOPINDEX, CB_SETTOPINDEX, CB_GETDROPPEDWIDTH,
;               CB_GETHORIZONTALEXTENT, CB_SETHORIZONTALEXTENT (needs WS_HSCROLL), CB_GETCOMBOBOXINFO,
;               CB_GETEXTENDEDUI, CB_SETEXTENDEDUI, CB_GETMINVISIBLE, CB_GETCUEBANNER, CB_INITSTORAGE.
;             - The text field is no window of its own, so COMBOBOXINFO.hwndItem is 0.
;             - The parent gets WM_COMMAND with CBN_SELCHANGE, CBN_EDITCHANGE, CBN_DROPDOWN,
;               CBN_CLOSEUP, CBN_SELENDOK, CBN_SELENDCANCEL, CBN_SETFOCUS and CBN_KILLFOCUS.
;             - The height of the control is the height of the field, without the list.
;             - Keyboard: F4 or Alt + arrow open and close the list, the arrows select, Enter accepts,
;               Esc goes back to the previous item.
;             - The text comes from NeoEdit. The list is a NeoList in a NeoPopup, it exists all the
;               time.
;             - Dialog resource: CONTROL "", ID, "OAC_NeoComboBox", CBS_DROPDOWNLIST | WS_TABSTOP,
;                                        x, y, w, h

Object NeoComboBox, NeoComboBoxID, NeoEdit
  RedefineMethod    DoAccess,       DWORD, SDWORD
  RedefineMethod    Done
  RedefineMethod    GetAccess,      PNEO_ACCESS_INFO
  RedefineMethod    GetTextRect,    PRECT
  RedefineMethod    OnChar,         WPARAM, LPARAM
  RedefineMethod    OnCreate,       WPARAM, LPARAM
  RedefineMethod    OnEnable,       WPARAM, LPARAM
  RedefineMethod    OnGetDlgCode,   WPARAM, LPARAM
  RedefineMethod    OnKeyDown,      WPARAM, LPARAM
  RedefineMethod    OnKillFocus,    WPARAM, LPARAM
  RedefineMethod    OnMouseWheel,   WPARAM, LPARAM
  RedefineMethod    OnSetCursor,    WPARAM, LPARAM
  RedefineMethod    OnSetText,      WPARAM, LPARAM
  RedefineMethod    Paint,          PRECT
  RedefineMethod    PartAt,         SDWORD, SDWORD
  RedefineMethod    PartDrag,       SDWORD, SDWORD
  RedefineMethod    PartPress,      DWORD, SDWORD, SDWORD
  RedefineMethod    SendCommand,    DWORD
  RedefineMethod    ShowMenu,       SDWORD, SDWORD
  RedefineMethod    Startup
  RedefineMethod    UpdateCaret
  RedefineMethod    WndProc,        DWORD, WPARAM, LPARAM

  VirtualMethod     CloseUp,        DWORD
  VirtualMethod     DropDown
  VirtualMethod     IsDropList
  VirtualMethod     PaintImage,     HDC, DWORD, PRECT
  VirtualMethod     Toggle
  VirtualMethod     UpdateText

  VirtualEvent      OnCbAdd,        CB_ADDSTRING
  VirtualEvent      OnCbDelete,     CB_DELETESTRING
  VirtualEvent      OnCbFind,       CB_FINDSTRING
  VirtualEvent      OnCbFindExact,  CB_FINDSTRINGEXACT
  VirtualEvent      OnCbGetCount,   CB_GETCOUNT
  VirtualEvent      OnCbGetCurSel,  CB_GETCURSEL
  VirtualEvent      OnCbGetData,    CB_GETITEMDATA
  VirtualEvent      OnCbGetText,    CB_GETLBTEXT
  VirtualEvent      OnCbGetTextLen, CB_GETLBTEXTLEN
  VirtualEvent      OnCbGetEditSel, CB_GETEDITSEL
  VirtualEvent      OnCbGetDropRect,CB_GETDROPPEDCONTROLRECT
  VirtualEvent      OnCbGetDropped, CB_GETDROPPEDSTATE
  VirtualEvent      OnCbGetCue,     CB_GETCUEBANNER
  VirtualEvent      OnCbGetDropWidth,CB_GETDROPPEDWIDTH
  VirtualEvent      OnCbGetExtent,  CB_GETHORIZONTALEXTENT
  VirtualEvent      OnCbGetHeight,  CB_GETITEMHEIGHT
  VirtualEvent      OnCbGetInfo,    CB_GETCOMBOBOXINFO
  VirtualEvent      OnCbGetRows,    CB_GETMINVISIBLE
  VirtualEvent      OnCbGetTop,     CB_GETTOPINDEX
  VirtualEvent      OnCbGetUI,      CB_GETEXTENDEDUI
  VirtualEvent      OnCbInsert,     CB_INSERTSTRING
  VirtualEvent      OnCbLimit,      CB_LIMITTEXT
  VirtualEvent      OnCbReset,      CB_RESETCONTENT
  VirtualEvent      OnCbSelString,  CB_SELECTSTRING
  VirtualEvent      OnCbSetCue,     CB_SETCUEBANNER
  VirtualEvent      OnCbSetCurSel,  CB_SETCURSEL
  VirtualEvent      OnCbSetData,    CB_SETITEMDATA
  VirtualEvent      OnCbSetDropWidth,CB_SETDROPPEDWIDTH
  VirtualEvent      OnCbSetEditSel, CB_SETEDITSEL
  VirtualEvent      OnCbSetExtent,  CB_SETHORIZONTALEXTENT
  VirtualEvent      OnCbSetHeight,  CB_SETITEMHEIGHT
  VirtualEvent      OnCbSetRows,    CB_SETMINVISIBLE
  VirtualEvent      OnCbSetTop,     CB_SETTOPINDEX
  VirtualEvent      OnCbSetUI,      CB_SETEXTENDEDUI
  VirtualEvent      OnCbShow,       CB_SHOWDROPDOWN
  VirtualEvent      OnCbStorage,    CB_INITSTORAGE
  VirtualEvent      OnPopupEnd,     WM_NEO_POPUPEND
  VirtualEvent      OnSysKeyDown,   WM_SYSKEYDOWN
  VirtualEvent      OnCommand,      WM_COMMAND

  Embed             Popup,          NeoPopup
  Embed             List,           NeoDropList
  DefineVariable    dComboStyle,    DWORD,      0       ;CBS_xxx
  DefineVariable    dPrevSel,       DWORD,      NEO_NOITEM ;Selection when the list was opened
  DefineVariable    pPrevText,      PSTRING,    NULL    ;Text when the list was opened, not an item
  DefineVariable    dMaxRows,       DWORD,      10      ;Largest number of visible items
  DefineVariable    dDropWidth,     DWORD,      0       ;Smallest width of the list in pixels
  DefineVariable    dInList,        DWORD,      FALSE   ;PaintImage is called by the list
  DefineVariable    dExtendedUI,    DWORD,      FALSE   ;CB_SETEXTENDEDUI: the arrow down opens the list
  DefineVariable    dSilent,        DWORD,      TRUE    ;Changes of the text are not notified

  RedefineVariable  pClassName,     offset szNeoComboBoxClass
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NEO_COMBO_ARROW       equ   26                          ;Width of the arrow at 96 DPI

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoDropList.PaintImage
; Purpose:    Paint the image of an item. The combo box knows it. The indent is only used in the list.
; Arguments:  Arg1: Index.
;             Arg2: -> RECT, area of the text.
; Return:     eax = Width that is used by the image.

Method NeoDropList.PaintImage, uses xbx xsi, dIndex:DWORD, pRect:PRECT
  local Rct:RECT

  SetObject xsi
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  xor ebx, ebx
  OCall xsi.GetItem, dIndex
  .if xax != NULL
    mov ebx, [xax].NEO_ITEM.sdSize                      ;Indent, set by NeoComboBoxEx
    .if ebx != 0
      OCall xsi.Scale, ebx
      mov ebx, eax
      add Rct.left, eax
    .endif
  .endif
  mov xax, [xsi].pOwner
  mov [xax].$Obj(NeoComboBox).dInList, TRUE
  OCall [xsi].pOwner::NeoComboBox.PaintImage, [xsi].Canvas.hDC, dIndex, addr Rct
  mov xcx, [xsi].pOwner
  m2z [xcx].$Obj(NeoComboBox).dInList
  add eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDropList.PartDrag
; Purpose:    Only a finger scrolls, the mouse selects when the button is released.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoDropList.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsTouchInput
  .if eax != FALSE
    ACall xsi.PartDrag, sdX, sdY
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDropList.PartPress
; Purpose:    Remember where a finger starts.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoDropList.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  m2m [xsi].sdDragY, sdY, eax
  m2m [xsi].dDragTop, [xsi].dTopItem, eax
  mov [xsi].dPanning, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoDropList.PartRelease
; Purpose:    Select the item and tell the combo box about it.
; Arguments:  Arg1: Part.
;             Arg2: TRUE if the mouse is still over this part.
; Return:     Nothing.

Method NeoDropList.PartRelease, uses xbx xsi, dPart:DWORD, dInside:DWORD
  SetObject xsi
  mov ebx, dPart
  dec ebx
  .if [xsi].dPanning != FALSE
    mov [xsi].dPanning, FALSE
  .elseif dInside != FALSE && ebx < [xsi].Items.dCount
    OCall xsi.SetCurSel, ebx
    OCall xsi.SendCommand, LBN_DBLCLK                   ;Last call, it can destroy the object
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.CloseUp
; Purpose:    Close the list.
; Arguments:  Arg1: TRUE = accept the selection, FALSE = go back to the previous one.
; Return:     Nothing.

Method NeoComboBox.CloseUp, uses xbx xsi, dAccept:DWORD
  SetObject xsi
  .if [xsi].Popup.dOpen != FALSE
    mov xbx, [xsi].hWnd
    OCall [xsi].Popup::NeoPopup.Close
    OCall xsi.Invalidate
    .if dAccept == FALSE
      mov eax, [xsi].dPrevSel
      .if eax != [xsi].List.dCurSel
        OCall [xsi].List::NeoDropList.SetCurSel, eax
        OCall xsi.UpdateText
        .if [xsi].pPrevText != NULL                     ;The text that was typed before
          mov [xsi].dSilent, TRUE
          OCall xsi.SetValue, [xsi].pPrevText
          OCall xsi.SetSel, 0, -1
          m2z [xsi].dSilent
        .endif
        OCall xsi.SendCommand, CBN_SELCHANGE            ;The old item is back
        invoke IsWindow, xbx                            ;The parent can destroy the object
        .if eax == FALSE
          ExitMethod
        .endif
      .endif
      OCall xsi.SendCommand, CBN_SELENDCANCEL
    .else
      OCall xsi.SendCommand, CBN_SELENDOK
    .endif
    invoke IsWindow, xbx                                ;The parent can destroy the object
    .if eax != FALSE
      OCall xsi.SendCommand, CBN_CLOSEUP
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.DoAccess
; Purpose:    Do what a screen reader asks for.
; Arguments:  Arg1: NAX_xxx.
;             Arg2: Not used.
; Return:     eax = NAR_OK or NAR_INVALID.

Method NeoComboBox.DoAccess, uses xsi, dAction:DWORD, sdValue:SDWORD
  SetObject xsi
  .if dAction == NAX_EXPAND
    invoke PostMessage, [xsi].hWnd, CB_SHOWDROPDOWN, TRUE, 0
    mov eax, NAR_OK
  .elseif dAction == NAX_COLLAPSE
    invoke PostMessage, [xsi].hWnd, CB_SHOWDROPDOWN, FALSE, 0
    mov eax, NAR_OK
  .else
    mov eax, NAR_INVALID
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.Done
; Purpose:    Finalize the NeoComboBox object.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBox.Done, uses xsi
  SetObject xsi
  OCall [xsi].List::NeoDropList.Done
  OCall [xsi].Popup::NeoPopup.Done
  invoke StrDispose, [xsi].pPrevText
  m2z [xsi].pPrevText
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.DropDown
; Purpose:    Open the list.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBox.DropDown, uses xbx xdi xsi
  local Rct:RECT, dRing:DWORD, BarSize:POINT

  SetObject xsi
  .if [xsi].Popup.dOpen == FALSE && !([xsi].dCtlState & NEOS_DISABLED)
    mov xbx, [xsi].hWnd
    OCall xsi.SendCommand, CBN_DROPDOWN                 ;The parent can fill the list now
    invoke IsWindow, xbx
    .if eax == FALSE
      ExitMethod
    .endif
    m2m [xsi].dPrevSel, [xsi].List.dCurSel, eax
    invoke StrDispose, [xsi].pPrevText
    m2z [xsi].pPrevText
    .if [xsi].List.dCurSel == NEO_NOITEM && [xsi].dLength != 0
      mov [xsi].pPrevText, $invoke(StrNew, [xsi].pText)
    .endif
    mov xax, [xsi].pTheme
    .if xax != [xsi].Popup.pTheme
      OCall [xsi].Popup::NeoPopup.SetTheme, xax
      OCall [xsi].List::NeoDropList.SetTheme, [xsi].pTheme
    .endif

    invoke GetWindowRect, [xsi].hWnd, addr Rct
    mov dRing, $32($OCall(xsi.Scale, NEO_POPUP_RING))
    mov ebx, eax
    neg ebx
    GrowRect Rct, ebx
    mov ebx, [xsi].List.Items.dCount
    .if ebx > [xsi].dMaxRows
      mov ebx, [xsi].dMaxRows
    .endif
    .if ebx == 0
      inc ebx
    .endif
    OCall [xsi].List::NeoDropList.GetItemHeight
    mul ebx
    mov ebx, eax
    OCall xsi.Scale, NEO_POPUP_RING + 1
    sub eax, dRing
    shl eax, 1                                          ;Border of the list
    add ebx, eax
    mov edi, Rct.right
    sub edi, Rct.left
    .if edi < [xsi].dDropWidth
      mov edi, [xsi].dDropWidth
    .endif
    mov eax, [xsi].List.dExtent
    .if eax >= edi && ([xsi].List.dStyle & WS_HSCROLL)
      OCall [xsi].List.HorzBar::NeoScrollBar.GetIdealSize, addr BarSize
      add ebx, BarSize.y
    .endif
    OCall [xsi].Popup::NeoPopup.Open, addr Rct, edi, ebx
    .if [xsi].List.dCurSel != NEO_NOITEM
      OCall [xsi].List::NeoDropList.ShowItem, [xsi].List.dCurSel
    .endif
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.GetAccess
; Purpose:    Describe the control for screen readers.
; Arguments:  Arg1: -> NEO_ACCESS_INFO, zeroed except dPart and pName.
; Return:     Nothing.

Method NeoComboBox.GetAccess, uses xbx xsi, pInfo:PNEO_ACCESS_INFO
  SetObject xsi
  mov xbx, pInfo
  ACall xsi.GetAccess, xbx
  mov [xbx].NEO_ACCESS_INFO.dType, UIA_ComboBoxControlTypeId
  BitSet [xbx].NEO_ACCESS_INFO.dPatterns, NAP_EXPAND
  .if [xsi].Popup.dOpen != FALSE
    BitSet [xbx].NEO_ACCESS_INFO.dFlags, NAF_EXPANDED
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.GetTextRect
; Purpose:    Return the area of the text.
; Arguments:  Arg1: -> RECT, client coordinates.
; Return:     Nothing.

Method NeoComboBox.GetTextRect, uses xbx xsi, pRect:PRECT
  SetObject xsi
  mov xbx, pRect
  ACall xsi.GetTextRect, xbx
  OCall xsi.Scale, NEO_COMBO_ARROW - 8                  ;8 pixels are already free
  sub [xbx].RECT.right, eax
  .if [xsi].List.hWnd != 0
    OCall xsi.PaintImage, 0, [xsi].List.dCurSel, xbx    ;Only the width
    add [xbx].RECT.left, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.IsDropList
; Purpose:    Check if the text can't be typed.
; Arguments:  None.
; Return:     eax = TRUE for CBS_DROPDOWNLIST.

Method NeoComboBox.IsDropList
  SetObject xcx
  mov edx, [xcx].dComboStyle
  and edx, CBS_DROPDOWNLIST
  xor eax, eax
  .if edx == CBS_DROPDOWNLIST
    inc eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbAdd
; Purpose:    Event procedure for CB_ADDSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbAdd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_ADDSTRING, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbDelete
; Purpose:    Event procedure for CB_DELETESTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items or CB_ERR.

Method NeoComboBox.OnCbDelete, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, $32($invoke(SendMessage, [xsi].List.hWnd, LB_DELETESTRING, wParam, 0))
  .if [xsi].List.dCurSel == NEO_NOITEM
    OCall xsi.UpdateText
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbFind
; Purpose:    Event procedure for CB_FINDSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbFind,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_FINDSTRING, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbFindExact
; Purpose:    Event procedure for CB_FINDSTRINGEXACT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbFindExact,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_FINDSTRINGEXACT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetCount
; Purpose:    Event procedure for CB_GETCOUNT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbGetCount,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_GETCOUNT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetCue
; Purpose:    Event procedure for CB_GETCUEBANNER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if there is a hint. It is always WIDE.


Method NeoComboBox.OnCbGetCue, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.OnEditGetCue, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetCurSel
; Purpose:    Event procedure for CB_GETCURSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbGetCurSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_GETCURSEL, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetData
; Purpose:    Event procedure for CB_GETITEMDATA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbGetData,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_GETITEMDATA, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetDropRect
; Purpose:    Event procedure for CB_GETDROPPEDCONTROLRECT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoComboBox.OnCbGetDropRect,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke GetWindowRect, [xcx].Popup.hWnd, PRECT ptr lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetDropped
; Purpose:    Event procedure for CB_GETDROPPEDSTATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the list is open.

Method NeoComboBox.OnCbGetDropped,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].Popup.dOpen
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetDropWidth
; Purpose:    Event procedure for CB_GETDROPPEDWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width of the list in pixels.


Method NeoComboBox.OnCbGetDropWidth, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov eax, Rct.right
  .if eax < [xsi].dDropWidth
    mov eax, [xsi].dDropWidth
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetEditSel
; Purpose:    Event procedure for CB_GETEDITSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Start (LOWORD) and end (HIWORD).

Method NeoComboBox.OnCbGetEditSel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnEditGetSel, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetExtent
; Purpose:    Event procedure for CB_GETHORIZONTALEXTENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width in pixels.


Method NeoComboBox.OnCbGetExtent,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].List.dExtent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetHeight
; Purpose:    Event procedure for CB_GETITEMHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Height of the field (wParam = -1) or of an item in pixels.


Method NeoComboBox.OnCbGetHeight, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  .if DWORD ptr wParam == -1
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.Scale, 2*(NEO_EDIT_RING + 1)
    mov ecx, eax
    mov eax, Rct.bottom
    sub eax, ecx
    sMax eax, 0, eax
  .else
    OCall [xsi].List::NeoDropList.GetItemHeight
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetInfo
; Purpose:    Event procedure for CB_GETCOMBOBOXINFO message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if succeeded.


Method NeoComboBox.OnCbGetInfo, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xbx, lParam
  .if xbx == NULL || [xbx].COMBOBOXINFO.cbSize != sizeof(COMBOBOXINFO)
    xor eax, eax
  .else
    OCall xsi.GetTextRect, addr [xbx].COMBOBOXINFO.rcItem
    invoke GetClientRect, [xsi].hWnd, addr [xbx].COMBOBOXINFO.rcButton
    OCall xsi.Scale, NEO_EDIT_RING + 1
    add [xbx].COMBOBOXINFO.rcButton.top, eax
    sub [xbx].COMBOBOXINFO.rcButton.bottom, eax
    sub [xbx].COMBOBOXINFO.rcButton.right, eax
    OCall xsi.Scale, NEO_COMBO_ARROW
    mov ecx, [xbx].COMBOBOXINFO.rcButton.right
    sub ecx, eax
    mov [xbx].COMBOBOXINFO.rcButton.left, ecx
    xor eax, eax
    .if [xsi].Popup.dOpen != FALSE
      mov eax, STATE_SYSTEM_PRESSED
    .endif
    mov [xbx].COMBOBOXINFO.stateButton, eax
    m2m [xbx].COMBOBOXINFO.hwndCombo, [xsi].hWnd, xax
    m2z [xbx].COMBOBOXINFO.hwndItem
    m2m [xbx].COMBOBOXINFO.hwndList, [xsi].List.hWnd, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetRows
; Purpose:    Event procedure for CB_GETMINVISIBLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Largest number of visible items.


Method NeoComboBox.OnCbGetRows,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dMaxRows
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetText
; Purpose:    Event procedure for CB_GETLBTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbGetText,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_GETTEXT, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetTextLen
; Purpose:    Event procedure for CB_GETLBTEXTLEN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbGetTextLen,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_GETTEXTLEN, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetTop
; Purpose:    Event procedure for CB_GETTOPINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index of the first visible item.


Method NeoComboBox.OnCbGetTop,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].List.dTopItem
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbGetUI
; Purpose:    Event procedure for CB_GETEXTENDEDUI message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the arrow down opens the list.


Method NeoComboBox.OnCbGetUI,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, [xcx].dExtendedUI
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbInsert
; Purpose:    Event procedure for CB_INSERTSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbInsert,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_INSERTSTRING, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbLimit
; Purpose:    Event procedure for CB_LIMITTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoComboBox.OnCbLimit,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnEditSetLimit, wParam, lParam
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbReset
; Purpose:    Event procedure for CB_RESETCONTENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnCbReset, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].List::NeoDropList.ResetItems
  OCall xsi.UpdateText
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSelString
; Purpose:    Event procedure for CB_SELECTSTRING message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Index or CB_ERR.

Method NeoComboBox.OnCbSelString, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].List::NeoDropList.FindItem, DWORD ptr wParam, PSTRING ptr lParam
  .if eax != NEO_NOITEM
    OCall xsi.OnCbSetCurSel, xax, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetCue
; Purpose:    Event procedure for CB_SETCUEBANNER message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoComboBox.OnCbSetCue,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.OnEditSetCue, 0, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetCurSel
; Purpose:    Event procedure for CB_SETCURSEL message.
; Arguments:  Arg1: First message parameter, index or -1.
;             Arg2: Second message parameter.
; Return:     eax = Index or CB_ERR.

Method NeoComboBox.OnCbSetCurSel, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].List::NeoDropList.SetCurSel, DWORD ptr wParam
  OCall xsi.UpdateText
  mov eax, [xsi].List.dCurSel
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetData
; Purpose:    Event procedure for CB_SETITEMDATA message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     xax = Result of the list.

Method NeoComboBox.OnCbSetData,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  invoke SendMessage, [xcx].List.hWnd, LB_SETITEMDATA, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetDropWidth
; Purpose:    Event procedure for CB_SETDROPPEDWIDTH message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Width.

Method NeoComboBox.OnCbSetDropWidth,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  mov [xcx].dDropWidth, eax
  OCall xcx.OnCbGetDropWidth, 0, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetEditSel
; Purpose:    Event procedure for CB_SETEDITSEL message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoComboBox.OnCbSetEditSel,, wParam:WPARAM, lParam:LPARAM
  local dStart:DWORD, dEnd:DWORD

  SetObject xcx
  movsx eax, lParam.DOUBLEWORD.LoWrd
  mov dStart, eax
  movsx eax, lParam.DOUBLEWORD.HiWrd
  mov dEnd, eax
  .if dStart == -1
    OCall xcx.OnEditSetSel, -1, 0
  .else
    OCall xcx.SetSel, dStart, dEnd
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetExtent
; Purpose:    Event procedure for CB_SETHORIZONTALEXTENT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoComboBox.OnCbSetExtent, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall [xsi].List::NeoDropList.OnListSetExtent, wParam, 0
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetHeight
; Purpose:    Event procedure for CB_SETITEMHEIGHT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero or CB_ERR.


Method NeoComboBox.OnCbSetHeight, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Rct:RECT

  SetObject xsi
  .if DWORD ptr wParam == -1                            ;The field: the control gets another height
    movzx ebx, WORD ptr lParam
    .if ebx == 0 || ebx > 255
      mov eax, CB_ERR
    .else
      invoke GetWindowRect, [xsi].hWnd, addr Rct
      mov eax, Rct.left
      sub Rct.right, eax
      OCall xsi.Scale, 2*(NEO_EDIT_RING + 1)
      add ebx, eax
      invoke SetWindowPos, [xsi].hWnd, 0, 0, 0, Rct.right, ebx, SWP_NOMOVE or SWP_NOZORDER or SWP_NOACTIVATE
      xor eax, eax
    .endif
  .else
    OCall [xsi].List::NeoDropList.OnListSetHeight, 0, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetRows
; Purpose:    Event procedure for CB_SETMINVISIBLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoComboBox.OnCbSetRows,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  mov eax, DWORD ptr wParam
  .if eax != 0
    mov [xcx].dMaxRows, eax
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetTop
; Purpose:    Event procedure for CB_SETTOPINDEX message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero or CB_ERR.


Method NeoComboBox.OnCbSetTop, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  .if eax < [xsi].List.Items.dCount
    OCall [xsi].List::NeoDropList.SetTopItem, eax
    xor eax, eax
  .else
    mov eax, CB_ERR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbSetUI
; Purpose:    Event procedure for CB_SETEXTENDEDUI message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.


Method NeoComboBox.OnCbSetUI,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  xor eax, eax
  .if wParam != FALSE
    inc eax
  .endif
  mov [xcx].dExtendedUI, eax
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbShow
; Purpose:    Event procedure for CB_SHOWDROPDOWN message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE.

Method NeoComboBox.OnCbShow,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if wParam != FALSE
    OCall xcx.DropDown
  .else
    OCall xcx.CloseUp, FALSE
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCbStorage
; Purpose:    Event procedure for CB_INITSTORAGE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Number of items that fit. The memory grows with the items.


Method NeoComboBox.OnCbStorage,, wParam:WPARAM, lParam:LPARAM
  mov eax, DWORD ptr wParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnChar
; Purpose:    Event procedure for WM_CHAR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnChar, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsDropList
  .if eax != FALSE
    OCall [xsi].List::NeoDropList.OnChar, wParam, lParam ;Search
  .elseif wParam != VK_RETURN && wParam != VK_ESCAPE
    ACall xsi.OnChar, wParam, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCommand
; Purpose:    Event procedure for WM_COMMAND message. It comes from the list.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnCommand, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx ebx, wParam.DOUBLEWORD.HiWrd
  mov xdi, [xsi].hWnd
  .if ebx == LBN_SELCHANGE                              ;Keyboard
    OCall xsi.UpdateText
    OCall xsi.SendCommand, CBN_SELCHANGE                ;Last call, it can destroy the object
  .elseif ebx == LBN_DBLCLK                             ;An item was clicked
    mov ebx, [xsi].dPrevSel
    OCall xsi.UpdateText
    OCall xsi.CloseUp, TRUE
    invoke IsWindow, xdi
    .if eax != FALSE && ebx != [xsi].List.dCurSel
      OCall xsi.SendCommand, CBN_SELCHANGE              ;Last call, it can destroy the object
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnCreate
; Purpose:    Event procedure for WM_CREATE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnCreate, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  local Def:DEF_NEOCONTROL

  SetObject xsi
  ACall xsi.OnCreate, wParam, lParam
  ;The style bits have other meanings for NeoEdit
  mov eax, [xsi].dStyle
  mov [xsi].dComboStyle, eax
  and [xsi].dStyle, 0FFFF0000h
  OCall xsi.IsDropList
  .if eax != FALSE
    BitSet [xsi].dStyle, ES_READONLY
    OCall xsi.SetValue, NULL
  .endif

  OCall [xsi].Popup::NeoPopup.Init, xsi, [xsi].hWnd
  invoke MemZero, addr Def, sizeof(DEF_NEOCONTROL)
  mov Def.dStyle, LBS_NOTIFY
  .ifBitSet [xsi].dComboStyle, CBS_SORT
    mov Def.dStyle, LBS_NOTIFY or LBS_SORT
  .endif
  mov eax, [xsi].dComboStyle
  and eax, WS_HSCROLL
  mov ebx, eax
  OCall [xsi].List::NeoDropList.Init, xsi, [xsi].Popup.hWnd, addr Def
  or [xsi].List.dStyle, ebx                             ;No scrollbar of Windows
  m2m [xsi].Popup.hContent, [xsi].List.hWnd, xax
  m2z [xsi].dSilent
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnEnable
; Purpose:    Event procedure for WM_ENABLE message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnEnable, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp, FALSE
  ACall xsi.OnEnable, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnGetDlgCode
; Purpose:    Event procedure for WM_GETDLGCODE message. An open list needs Enter and Esc.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> MSG or NULL.
; Return:     eax = DLGC_xxx.

Method NeoComboBox.OnGetDlgCode, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DLGC_WANTARROWS or DLGC_WANTCHARS
  OCall xsi.IsDropList
  .if eax == FALSE
    or ebx, DLGC_HASSETSEL
  .endif
  mov xcx, lParam
  .if xcx != NULL && [xsi].Popup.dOpen != FALSE
    .if [xcx].MSG.message == WM_KEYDOWN
      .if [xcx].MSG.wParam == VK_RETURN || [xcx].MSG.wParam == VK_ESCAPE
        or ebx, DLGC_WANTMESSAGE
      .endif
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnKeyDown
; Purpose:    Event procedure for WM_KEYDOWN message.
; Arguments:  Arg1: First message parameter, virtual key code.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnKeyDown, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov ebx, DWORD ptr wParam
  mov edi, $32($OCall(xsi.IsDropList))
  .if ebx == VK_F4 && [xsi].dExtendedUI == FALSE
    OCall xsi.Toggle
  .elseif ebx == VK_DOWN && [xsi].dExtendedUI != FALSE && [xsi].Popup.dOpen == FALSE
    OCall xsi.DropDown
  .elseif ebx == VK_RETURN && [xsi].Popup.dOpen != FALSE
    OCall xsi.CloseUp, TRUE
  .elseif ebx == VK_ESCAPE && [xsi].Popup.dOpen != FALSE
    OCall xsi.CloseUp, FALSE
  .elseif ebx == VK_UP || ebx == VK_DOWN || ebx == VK_PRIOR || ebx == VK_NEXT || \
          (edi != FALSE && (ebx == VK_HOME || ebx == VK_END || ebx == VK_LEFT || ebx == VK_RIGHT))
    OCall [xsi].List::NeoDropList.OnKeyDown, wParam, lParam ;=> OnCommand
  .elseif edi == FALSE
    ACall xsi.OnKeyDown, wParam, lParam
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnKillFocus
; Purpose:    Event procedure for WM_KILLFOCUS message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnKillFocus, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.CloseUp, FALSE
  ACall xsi.OnKillFocus, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnMouseWheel
; Purpose:    Event procedure for WM_MOUSEWHEEL message. It scrolls the open list. A closed one lets the
;             parent scroll, the selection doesn't change by accident.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnMouseWheel,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  .if [xcx].Popup.dOpen != FALSE
    OCall [xcx].List::NeoDropList.OnMouseWheel, wParam, lParam
    xor eax, eax
  .else
    OCall xcx.DefProc, WM_MOUSEWHEEL, wParam, lParam
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnPopupEnd
; Purpose:    Event procedure for WM_NEO_POPUPEND message, a click outside of the list.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnPopupEnd,, wParam:WPARAM, lParam:LPARAM
  SetObject xcx
  OCall xcx.CloseUp, FALSE
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnSetCursor
; Purpose:    Event procedure for WM_SETCURSOR message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = TRUE if the cursor was set.

Method NeoComboBox.OnSetCursor, uses xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT

  SetObject xsi
  invoke GetCursorPos, addr Pnt
  invoke ScreenToClient, [xsi].hWnd, addr Pnt
  OCall xsi.PartAt, Pnt.x, Pnt.y
  .if eax == 1
    OCall xsi.IsDropList
    .if eax == FALSE
      ACall xsi.OnSetCursor, wParam, lParam
      ExitMethod
    .endif
  .endif
  OCall xsi.DefProc, WM_SETCURSOR, wParam, lParam
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnSetText
; Purpose:    Event procedure for WM_SETTEXT message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter, -> text.
; Return:     eax = TRUE if succeeded. The text of CBS_DROPDOWNLIST can only be selected.

Method NeoComboBox.OnSetText, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.IsDropList
  .if eax == FALSE
    ACall xsi.OnSetText, wParam, lParam
  .else
    mov eax, CB_ERR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.OnSysKeyDown
; Purpose:    Event procedure for WM_SYSKEYDOWN message. Alt + arrow opens and closes the list.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoComboBox.OnSysKeyDown, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  OCall xsi.DefProc, WM_SYSKEYDOWN, wParam, lParam      ;Always, otherwise Alt opens the menu
  .if wParam == VK_DOWN || wParam == VK_UP
    OCall xsi.Toggle                                    ;Last call, it can destroy the object
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.Paint
; Purpose:    Paint the field.
; Arguments:  Arg1: -> Client RECT.
; Return:     Nothing.

Method NeoComboBox.Paint, uses xbx xdi xsi, pRect:PRECT
  local Rct:RECT, dRadius:DWORD, dPixel:DWORD, dClrText:DWORD, dClrBorder:DWORD, hPrevFont:HFONT
  local pShowText:PSTRING

  SetObject xsi
  mov xbx, pRect
  mov dClrText, NTC_TEXT
  .ifBitSet [xsi].dCtlState, NEOS_DISABLED
    mov dClrText, NTC_TEXT_DISABLED
  .endif

  OCall xsi.IsDropList
  .if eax == FALSE
    ACall xsi.Paint, xbx
  .else
    mov dRadius, $32($OCall(xsi.Scale, NEO_RADIUS))
    mov dPixel, $32($OCall(xsi.Scale, 1))
    OCall xsi.PaintFocus, xbx
    CloneRect Rct, RECT ptr [xbx], xax
    mov ebx, $32($OCall(xsi.Scale, -NEO_POPUP_RING))
    GrowRect Rct, ebx
    mov dClrBorder, NTC_BORDER
    mov edi, NTC_FACE
    .ifBitSet [xsi].dCtlState, NEOS_DISABLED
      mov dClrBorder, NTC_BORDER_DISABLED
      mov edi, NTC_FACE_DISABLED
    .elseif [xsi].dHotPart != NEO_PART_NONE || [xsi].Popup.dOpen != FALSE
      mov dClrBorder, NTC_BORDER_HOT
      mov edi, NTC_FACE_HOT
    .endif
    OCall xsi.GetFrameColor, dClrBorder
    OCall xsi.FillBox, addr Rct, dRadius, eax
    mov ebx, dPixel
    neg ebx
    GrowRect Rct, ebx
    OCall xsi.GetColor, edi
    mov ebx, dRadius
    sub ebx, dPixel
    OCall xsi.FillBox, addr Rct, ebx, eax
    OCall xsi.PaintFrameEdge, addr Rct, NEO_EDGE_SUNKEN

    ;Text of the selected item, or the hint
    mov xax, [xsi].pText
    .if [xsi].dLength == 0
      mov xax, [xsi].pCue
      mov edi, NTC_TEXT_DISABLED
    .else
      mov edi, dClrText
    .endif
    .if xax != NULL
      mov pShowText, xax
      OCall xsi.GetTextRect, addr Rct
      OCall xsi.OnGetFont, 0, 0
      mov hPrevFont, $invoke(SelectObject, [xsi].Canvas.hDC, xax)
      invoke SetBkMode, [xsi].Canvas.hDC, TRANSPARENT
      OCall xsi.GetColor, edi
      invoke SetTextColor, [xsi].Canvas.hDC, eax
      invoke DrawText, [xsi].Canvas.hDC, pShowText, -1, addr Rct, \
                       DT_SINGLELINE or DT_VCENTER or DT_NOPREFIX or DT_END_ELLIPSIS
      invoke SelectObject, [xsi].Canvas.hDC, hPrevFont
    .endif
  .endif

  ;Image and arrow
  OCall xsi.GetTextRect, addr Rct
  OCall xsi.PaintImage, 0, [xsi].List.dCurSel, addr Rct
  sub Rct.left, eax
  OCall xsi.PaintImage, [xsi].Canvas.hDC, [xsi].List.dCurSel, addr Rct
  invoke GdiFlush
  mov xbx, pRect
  CloneRect Rct, RECT ptr [xbx], xax
  OCall xsi.Scale, NEO_POPUP_RING
  sub Rct.right, eax
  OCall xsi.Scale, NEO_COMBO_ARROW
  mov ecx, Rct.right
  sub ecx, eax
  mov Rct.left, ecx
  OCall xsi.GetColor, dClrText
  OCall xsi.DrawArrow, addr Rct, NEO_ARROW_DOWN, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.PaintImage
; Purpose:    Paint the image of an item. NeoComboBoxEx redefines it.
; Arguments:  Arg1: Device context HANDLE, 0 = only return the width.
;             Arg2: Index or NEO_NOITEM.
;             Arg3: -> RECT, area of image and text.
; Return:     eax = Width that is used by the image.

Method NeoComboBox.PaintImage,, hDC:HDC, dIndex:DWORD, pRect:PRECT
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.PartAt
; Purpose:    Return the part at a position.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     eax = 1: text, 2: arrow, NEO_PART_NONE.

Method NeoComboBox.PartAt, uses xbx xsi, sdX:SDWORD, sdY:SDWORD
  local Rct:RECT

  SetObject xsi
  mov ebx, $32($ACall(xsi.PartAt, sdX, sdY))
  .if ebx != NEO_PART_NONE
    invoke GetClientRect, [xsi].hWnd, addr Rct
    OCall xsi.Scale, NEO_POPUP_RING + NEO_COMBO_ARROW
    mov ecx, Rct.right
    sub ecx, eax
    .if SDWORD ptr ecx <= sdX
      mov ebx, 2
    .endif
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.PartDrag
; Purpose:    The mouse moves with the button down.
; Arguments:  Arg1: X position in client coordinates.
;             Arg2: Y position in client coordinates.
; Return:     Nothing.

Method NeoComboBox.PartDrag, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsDropList
  .if eax == FALSE && [xsi].dPressedPart == 1
    ACall xsi.PartDrag, sdX, sdY
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.PartPress
; Purpose:    Open or close the list, or place the caret.
; Arguments:  Arg1: Part.
;             Arg2: X position in client coordinates.
;             Arg3: Y position in client coordinates.
; Return:     Nothing.

Method NeoComboBox.PartPress, uses xsi, dPart:DWORD, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsDropList
  .if eax != FALSE || dPart == 2
    OCall xsi.Toggle
  .else
    OCall xsi.CloseUp, TRUE
    ACall xsi.PartPress, dPart, sdX, sdY
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.SendCommand
; Purpose:    Send WM_COMMAND to the parent. The codes of NeoEdit are translated.
; Arguments:  Arg1: CBN_xxx or EN_xxx.
; Return:     Nothing.

Method NeoComboBox.SendCommand, uses xbx xsi, dCode:DWORD
  SetObject xsi
  mov ebx, dCode
  .if ebx == EN_CHANGE
    .if [xsi].dSilent != FALSE
      ExitMethod
    .endif
    ;Typed text: select the item with the same text
    OCall [xsi].List::NeoDropList.FindExact, NEO_NOITEM, [xsi].pText
    OCall [xsi].List::NeoDropList.SetCurSel, eax
    mov ebx, CBN_EDITCHANGE
  .elseif ebx == EN_SETFOCUS
    mov ebx, CBN_SETFOCUS
  .elseif ebx == EN_KILLFOCUS
    mov ebx, CBN_KILLFOCUS
  .elseif ebx >= 100h
    ExitMethod
  .endif
  ACall xsi.SendCommand, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.ShowMenu
; Purpose:    Show the context menu of the text.
; Arguments:  Arg1: X position on the screen.
;             Arg2: Y position on the screen.
; Return:     Nothing.

Method NeoComboBox.ShowMenu, uses xsi, sdX:SDWORD, sdY:SDWORD
  SetObject xsi
  OCall xsi.IsDropList
  .if eax == FALSE
    OCall xsi.CloseUp, TRUE
    ACall xsi.ShowMenu, sdX, sdY
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.Toggle
; Purpose:    Open or close the list.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBox.Toggle
  SetObject xcx
  .if [xcx].Popup.dOpen == FALSE
    OCall xcx.DropDown
  .else
    OCall xcx.CloseUp, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.UpdateCaret
; Purpose:    Place the caret. CBS_DROPDOWNLIST has none.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBox.UpdateCaret, uses xsi
  SetObject xsi
  OCall xsi.IsDropList
  .if eax == FALSE
    ACall xsi.UpdateCaret
  .else
    OCall xsi.Invalidate
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.UpdateText
; Purpose:    Show the text of the selected item.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBox.UpdateText, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  OCall [xsi].List::NeoDropList.GetItem, [xsi].List.dCurSel
  .if xax != NULL
    lea xbx, [xax + sizeof(NEO_ITEM)]
  .endif
  mov [xsi].dSilent, TRUE
  OCall xsi.SetValue, xbx
  OCall xsi.IsDropList
  .if eax == FALSE && [xsi].dCtlState & NEOS_FOCUSED
    OCall xsi.SetSel, 0, -1
  .endif
  m2z [xsi].dSilent
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoComboBox.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoComboBoxClass, $MethodAddr(NeoComboBox.WndProc)
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoComboBox.WndProc
; Purpose:    Window procedure. pSelf is the window HANDLE.
; Arguments:  Arg1: Message identifier.
;             Arg2: First message parameter.
;             Arg3: Second message parameter.
; Return:     xax = Result of the message.

Method NeoComboBox.WndProc,, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NCCREATE
    DCall pSelf::NeoControl.CreateInstance, lParam, NeoComboBoxID
  .endif
  DCall pSelf::NeoControl.WndProc, uMsg, wParam, lParam
MethodEnd

endif
