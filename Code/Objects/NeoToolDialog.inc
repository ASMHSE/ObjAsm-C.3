; ==================================================================================================
; Title:      NeoToolDialog.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of NeoToolDialog objects: dialog to customize a NeoToolbar.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


if IMPLEMENT
  CStr szNeoToolDialogClass, "OAC_NeoToolDialog"
else
  externdef szNeoToolDialogClass:CHR                    ;Defined in the object library
endif

ifndef NMTBCUSTOMIZEDLG
  NMTBCUSTOMIZEDLG struct                               ;TBN_INITCUSTOMIZE
    hdr       NMHDR     {}
    hDlg      HWND      ?
  NMTBCUSTOMIZEDLG ends
endif

WM_NEO_CUSTOMIZE      equ   WM_USER + 1                 ;To a window of this class: wParam = toolbar

;Control IDs. The parent can change the texts when it gets TBN_INITCUSTOMIZE, see NMTBCUSTOMIZEDLG
NTD_LIST_ALL          equ   110                         ;Available buttons
NTD_LIST_BAR          equ   111                         ;Buttons of the toolbar
NTD_ADD               equ   120
NTD_REMOVE            equ   121
NTD_UP                equ   122
NTD_DOWN              equ   123
NTD_RESET             equ   124
NTD_LABEL_ALL         equ   130
NTD_LABEL_BAR         equ   131
NTD_SEPARATOR         equ   132                         ;Hidden, the text of a separator in the lists

NTD_TEXT              equ   128                         ;Longest text of a button, with the zero

NEO_TOOL_ENTRY struct                                   ;Button that can be on the toolbar
  Button      TBBUTTON  {}
  cText       CHR       NTD_TEXT dup(?)
NEO_TOOL_ENTRY ends
PNEO_TOOL_ENTRY typedef ptr NEO_TOOL_ENTRY

; --------------------------------------------------------------------------------------------------
; Object:     NeoToolDialog
; Purpose:    Implement the dialog to customize a toolbar.
; Notes:      - A NeoToolbar shows it for TB_CUSTOMIZE, or for a double click on its background if it has the style
;               CCS_ADJUSTABLE. The program only needs MakeObjects for this object.
;             - Changes are seen in the toolbar at once.
;             - The parent of the toolbar gets the notifications of Windows:
;                 - TBN_BEGINADJUST, TBN_ENDADJUST.
;                 - TBN_INITCUSTOMIZE with NMTBCUSTOMIZEDLG. hDlg can be used to translate the texts, they
;                   are measured afterwards.
;                 - TBN_GETBUTTONINFO for iItem = 0, 1 ... until the result is FALSE: all buttons that are
;                   available.
;                 - TBN_QUERYINSERT and TBN_QUERYDELETE: iItem is the index. FALSE refuses the change.
;                 - TBN_TOOLBARCHANGE after each change.
;                 - TBN_RESET: the parent restores the buttons. TBNRF_ENDCUSTOMIZE closes the dialog.
;             - There is no button for help, TBN_CUSTHELP is not sent.
;             - The program needs NeoButton, NeoLabel and NeoListView.

Object NeoToolDialog, NeoToolDialogID, NeoDialog
  StaticMethod      Customize,      HWND
  RedefineMethod    Done
  RedefineMethod    GetIdealSize,   PPOINT
  RedefineMethod    Init,           POINTER, HWND, HWND
  RedefineMethod    Layout
  VirtualMethod     AddTool
  VirtualMethod     Changed
  VirtualMethod     FillAll,        SDWORD
  VirtualMethod     FillBar,        SDWORD
  VirtualMethod     MoveTool,       SDWORD
  VirtualMethod     Notify,         DWORD, DWORD
  VirtualMethod     ReadTools
  VirtualMethod     RemoveTool
  VirtualMethod     ResetTools
  VirtualMethod     UpdateButtons

  RedefineMethod    OnCommand,      WPARAM, LPARAM
  VirtualEvent      OnNotify,       WM_NOTIFY

  Private
  StaticMethod      AddControl,     PSTRING, PSTRING, DWORD, DWORD
  StaticMethod      AddList,        DWORD
  StaticMethod      AddRow,         HWND, DWORD, PTBBUTTON, PSTRING, LPARAM
  StaticMethod      GetCtlSize,     DWORD, PPOINT
  StaticMethod      GetSelected,    HWND
  StaticMethod      Measure
  StaticMethod      Place,          DWORD, SDWORD, SDWORD, SDWORD, SDWORD
  StaticMethod      SelectRow,      HWND, SDWORD
  PrivateEnd

  DefineVariable    hBar,           HWND,       0       ;Toolbar
  DefineVariable    pBar,           $ObjPtr(NeoToolbar), NULL
  DefineVariable    hAll,           HWND,       0
  DefineVariable    hTools,         HWND,       0
  DefineVariable    dFilling,       DWORD,      0       ;The lists are changed by the program
  DefineVariable    sdMidWidth,     SDWORD,     0       ;Add, Remove
  DefineVariable    sdEndWidth,     SDWORD,     0       ;The other buttons
  DefineVariable    sdBtnHeight,    SDWORD,     0
  DefineVariable    sdLblHeight,    SDWORD,     0
  Embed             Tools,          DataCollection      ;NEO_TOOL_ENTRY, all that are available
ObjectEnd

; --------------------------------------------------------------------------------------------------
; Object:     NeoToolLink
; Purpose:    Register the window class that connects NeoToolbar with NeoToolDialog. NeoToolbar creates a hidden
;             window of this class to show the dialog, so it doesn't need the object NeoToolDialog.

Object NeoToolLink, NeoToolLinkID, Primer
  StaticMethod      Startup
ObjectEnd


; ==================================================================================================

if IMPLEMENT

NTD_MARGIN            equ   16                          ;Metrics at 96 DPI
NTD_GAP               equ   8
NTD_LIST_WIDTH        equ   220
NTD_LIST_HEIGHT       equ   260
NTD_BUTTON            equ   88                          ;Smallest width of a button

.code
; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.AddControl
; Purpose:    Create a control.
; Arguments:  Arg1: -> Window class.
;             Arg2: -> Text.
;             Arg3: Style.
;             Arg4: Control ID.
; Return:     xax = Window HANDLE.

Method NeoToolDialog.AddControl, uses xbx xdi xsi, pClass:PSTRING, pString:PSTRING, dStyle:DWORD, dID:DWORD
  SetObject xsi
  mov ebx, dStyle
  or ebx, WS_CHILD
  mov edi, dID
  invoke CreateWindowEx, 0, pClass, pString, ebx, 0, 0, 0, 0, [xsi].hWnd, xdi, hInstance, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.AddList
; Purpose:    Create a list with one column and the images of the toolbar.
; Arguments:  Arg1: Control ID.
; Return:     xax = Window HANDLE.

Method NeoToolDialog.AddList, uses xbx xsi, dID:DWORD
  local Column:LVCOLUMN

  SetObject xsi
  OCall xsi.AddControl, $OfsCStr("OAC_NeoListView"), NULL, \
                        WS_VISIBLE or WS_TABSTOP or LVS_REPORT or LVS_NOCOLUMNHEADER or LVS_SINGLESEL or \
                        LVS_SHOWSELALWAYS or LVS_SHAREIMAGELISTS, dID
  mov xbx, xax
  invoke SendMessage, xbx, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_FULLROWSELECT, LVS_EX_FULLROWSELECT
  invoke SendMessage, [xsi].hBar, TB_GETIMAGELIST, 0, 0
  invoke SendMessage, xbx, LVM_SETIMAGELIST, LVSIL_SMALL, xax
  invoke MemZero, addr Column, sizeof(LVCOLUMN)
  mov Column.mask_, LVCF_WIDTH
  mov Column.cx_, 100
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 0, addr Column
  mov xax, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.AddRow
; Purpose:    Append a button to a list.
; Arguments:  Arg1: List HANDLE.
;             Arg2: Index.
;             Arg3: -> TBBUTTON.
;             Arg4: -> Text.
;             Arg5: Value of the row.
; Return:     Nothing.

Method NeoToolDialog.AddRow, uses xbx, hList:HWND, dIndex:DWORD, pButton:PTBBUTTON, pText:PSTRING, lValue:LPARAM
  local Item:LVITEM, cText[NTD_TEXT]:CHR

  invoke MemZero, addr Item, sizeof(LVITEM)
  mov Item.mask_, LVIF_TEXT or LVIF_IMAGE or LVIF_PARAM
  m2m Item.iItem, dIndex, eax
  m2m Item.lParam, lValue, xax
  mov xbx, pButton
  mov eax, [xbx].TBBUTTON.iBitmap
  .if [xbx].TBBUTTON.fsStyle & BTNS_SEP
    mov eax, I_IMAGENONE                                ;iBitmap is the width of a separator
    SetObject xcx
    invoke GetDlgItem, [xcx].hWnd, NTD_SEPARATOR
    mov xcx, xax
    invoke GetWindowText, xcx, addr cText, lengthof cText
    lea xax, cText
    mov pText, xax
    mov eax, I_IMAGENONE
  .endif
  mov Item.iImage, eax
  m2m Item.pszText, pText, xax
  invoke SendMessage, hList, LVM_INSERTITEM, 0, addr Item
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.AddTool
; Purpose:    Put the selected available button on the toolbar, behind the selected one there.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.AddTool, uses xbx xdi xsi
  local Item:LVITEM, Button:TBBUTTON, sdSelAll:SDWORD

  SetObject xsi
  mov sdSelAll, $32($OCall(xsi.GetSelected, [xsi].hAll))
  .if eax != -1
    mov Item.mask_, LVIF_PARAM
    mov Item.iItem, eax
    m2z Item.iSubItem
    invoke SendMessage, [xsi].hAll, LVM_GETITEM, 0, addr Item
    .if Item.lParam == -1
      invoke MemZero, addr Button, sizeof(TBBUTTON)
      mov Button.fsStyle, BTNS_SEP
      mov Button.idCommand, -1
    .else
      OCall [xsi].Tools::DataCollection.ItemAt, DWORD ptr Item.lParam
      mov xbx, xax
      invoke MemClone, addr Button, addr [xbx].NEO_TOOL_ENTRY.Button, sizeof(TBBUTTON)
      lea xax, [xbx].NEO_TOOL_ENTRY.cText
      mov Button.iString, xax
    .endif

    mov ebx, $32($OCall(xsi.GetSelected, [xsi].hTools))
    .if ebx == -1
      invoke SendMessage, [xsi].hTools, LVM_GETITEMCOUNT, 0, 0
      mov ebx, eax
    .else
      inc ebx
    .endif
    OCall xsi.Notify, TBN_QUERYINSERT, ebx
    .if eax != FALSE
      invoke SendMessage, [xsi].hBar, TB_INSERTBUTTON, xbx, addr Button
      OCall xsi.FillAll, sdSelAll
      OCall xsi.FillBar, ebx
      OCall xsi.Changed
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Changed
; Purpose:    The buttons of the toolbar have changed.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.Changed, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hBar, TB_AUTOSIZE, 0, 0
  OCall xsi.Notify, TBN_TOOLBARCHANGE, 0
  OCall xsi.UpdateButtons
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Customize
; Purpose:    Show the dialog for a toolbar until it is closed.
; Arguments:  Arg1: Toolbar HANDLE.
; Return:     Nothing.

Method NeoToolDialog.Customize, uses xsi, hToolbar:HWND
  local Info:NMTBCUSTOMIZEDLG, hRoot:HWND

  mov hRoot, $invoke(GetAncestor, hToolbar, GA_ROOT)
  New NeoToolDialog
  .if xax != NULL
    mov xsi, xax
    OCall xsi::NeoToolDialog.Init, NULL, hRoot, hToolbar
    .if [xsi].$Obj(NeoToolDialog).hWnd != 0
      OCall xsi::NeoToolDialog.Notify, TBN_BEGINADJUST, 0
      invoke MemZero, addr Info, sizeof(NMTBCUSTOMIZEDLG)
      m2m Info.hDlg, [xsi].$Obj(NeoToolDialog).hWnd, xax
      OCall [xsi].$Obj(NeoToolDialog).pBar::NeoToolbar.SendNotify, addr Info, TBN_INITCUSTOMIZE
      .if !(eax & TBNRF_ENDCUSTOMIZE)
        OCall xsi::NeoToolDialog.ReadTools
        OCall xsi::NeoToolDialog.FillAll, 0
        OCall xsi::NeoToolDialog.FillBar, -1
        OCall xsi::NeoToolDialog.UpdateButtons
        OCall xsi::NeoToolDialog.Measure
        OCall xsi::NeoToolDialog.Show
      .endif
      OCall xsi::NeoToolDialog.Notify, TBN_ENDADJUST, 0
    .endif
    Destroy xsi
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Done
; Purpose:    Finalize the object.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.Done, uses xsi
  SetObject xsi
  OCall [xsi].Tools::DataCollection.Done
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.FillAll
; Purpose:    Show the available buttons: a separator and all that are not on the toolbar.
; Arguments:  Arg1: Row to select.
; Return:     Nothing.

Method NeoToolDialog.FillAll, uses xbx xdi xsi, sdSelect:SDWORD
  local Button:TBBUTTON, dRow:DWORD

  SetObject xsi
  inc [xsi].dFilling
  invoke SendMessage, [xsi].hAll, WM_SETREDRAW, FALSE, 0
  invoke SendMessage, [xsi].hAll, LVM_DELETEALLITEMS, 0, 0
  invoke MemZero, addr Button, sizeof(TBBUTTON)
  mov Button.fsStyle, BTNS_SEP
  OCall xsi.AddRow, [xsi].hAll, 0, addr Button, NULL, -1
  mov dRow, 1
  xor ebx, ebx
  .while ebx < [xsi].Tools.dCount
    OCall [xsi].Tools::DataCollection.ItemAt, ebx
    mov xdi, xax
    mov eax, [xdi].NEO_TOOL_ENTRY.Button.idCommand
    invoke SendMessage, [xsi].hBar, TB_COMMANDTOINDEX, xax, 0
    .if eax == -1
      OCall xsi.AddRow, [xsi].hAll, dRow, addr [xdi].NEO_TOOL_ENTRY.Button, \
                        addr [xdi].NEO_TOOL_ENTRY.cText, xbx
      inc dRow
    .endif
    inc ebx
  .endw
  mov eax, sdSelect
  .if SDWORD ptr eax >= dRow
    mov eax, dRow
    dec eax
  .endif
  OCall xsi.SelectRow, [xsi].hAll, eax
  invoke SendMessage, [xsi].hAll, WM_SETREDRAW, TRUE, 0
  invoke InvalidateRect, [xsi].hAll, NULL, FALSE
  dec [xsi].dFilling
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.FillBar
; Purpose:    Show the buttons of the toolbar.
; Arguments:  Arg1: Row to select or -1.
; Return:     Nothing.

Method NeoToolDialog.FillBar, uses xbx xdi xsi, sdSelect:SDWORD
  local Button:TBBUTTON, cText[NEO_TOOL_TEXT]:CHR, pTool:POINTER

  SetObject xsi
  inc [xsi].dFilling
  invoke SendMessage, [xsi].hTools, WM_SETREDRAW, FALSE, 0
  invoke SendMessage, [xsi].hTools, LVM_DELETEALLITEMS, 0, 0
  invoke SendMessage, [xsi].hBar, TB_BUTTONCOUNT, 0, 0
  mov edi, eax
  xor ebx, ebx
  .while ebx < edi
    invoke SendMessage, [xsi].hBar, TB_GETBUTTON, xbx, addr Button
    OCall [xsi].pBar::NeoToolbar.GetButton, ebx
    .if xax != NULL
      mov pTool, xax
      OCall [xsi].pBar::NeoToolbar.GetButtonText, pTool, addr cText
      mov cText[sizeof(CHR)*(NTD_TEXT - 1)], 0
      OCall xsi.AddRow, [xsi].hTools, ebx, addr Button, addr cText, xbx
    .endif
    inc ebx
  .endw
  mov eax, sdSelect
  .if SDWORD ptr eax >= edi
    lea eax, [edi - 1]
  .endif
  OCall xsi.SelectRow, [xsi].hTools, eax
  invoke SendMessage, [xsi].hTools, WM_SETREDRAW, TRUE, 0
  invoke InvalidateRect, [xsi].hTools, NULL, FALSE
  dec [xsi].dFilling
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.GetCtlSize
; Purpose:    Return the size that a control needs.
; Arguments:  Arg1: Control ID.
;             Arg2: -> POINT.
; Return:     Nothing.

Method NeoToolDialog.GetCtlSize, uses xbx, dID:DWORD, pSize:PPOINT
  mov xbx, pSize
  m2z [xbx].POINT.x
  m2z [xbx].POINT.y
  SetObject xcx
  invoke GetDlgItem, [xcx].hWnd, dID
  .if xax != 0
    invoke GetWindowLongPtr, xax, GWLP_USERDATA
    .if xax != NULL
      OCall xax::NeoControl.GetIdealSize, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.GetIdealSize
; Purpose:    Return the size of the content.
; Arguments:  Arg1: -> POINT.
; Return:     Nothing.

Method NeoToolDialog.GetIdealSize, uses xbx xdi xsi, pSize:PPOINT
  SetObject xsi
  mov xbx, pSize
  mov edi, $32($OCall(xsi.Scale, 2*NTD_MARGIN + 3*NTD_GAP + 2*NTD_LIST_WIDTH))
  add edi, [xsi].sdMidWidth
  add edi, [xsi].sdEndWidth
  mov [xbx].POINT.x, edi
  mov edi, $32($OCall(xsi.Scale, 2*NTD_MARGIN + NTD_LIST_HEIGHT + 2))
  add edi, [xsi].sdLblHeight
  mov [xbx].POINT.y, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.GetSelected
; Purpose:    Return the selected row of a list.
; Arguments:  Arg1: List HANDLE.
; Return:     eax = Index or -1.

Method NeoToolDialog.GetSelected,, hList:HWND
  invoke SendMessage, hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Init
; Purpose:    Create the dialog.
; Arguments:  Arg1: -> Owner object or NULL.
;             Arg2: Parent window HANDLE.
;             Arg3: Toolbar HANDLE.
; Return:     Nothing.

Method NeoToolDialog.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND, hToolbar:HWND
  SetObject xsi
  m2m [xsi].hBar, hToolbar, xax
  mov [xsi].pBar, $invoke(GetWindowLongPtr, hToolbar, GWLP_USERDATA)
  OCall [xsi].Tools::DataCollection.Init, xsi, 32, 32, COL_MAX_CAPACITY
  mov [xsi].dDefaultID, IDCANCEL
  ACall xsi.Init, pOwner, hParentWnd, $OfsCStr("Customize toolbar")
  .if [xsi].hWnd != 0
    OCall xsi.AddControl, $OfsCStr("OAC_NeoLabel"), $OfsCStr("A&vailable buttons"), WS_VISIBLE, NTD_LABEL_ALL
    mov [xsi].hAll, $OCall(xsi.AddList, NTD_LIST_ALL)
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), $OfsCStr("&Add"), WS_VISIBLE or WS_TABSTOP, NTD_ADD
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), $OfsCStr("&Remove"), WS_VISIBLE or WS_TABSTOP, NTD_REMOVE
    OCall xsi.AddControl, $OfsCStr("OAC_NeoLabel"), $OfsCStr("&Toolbar buttons"), WS_VISIBLE, NTD_LABEL_BAR
    mov [xsi].hTools, $OCall(xsi.AddList, NTD_LIST_BAR)
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), $OfsCStr("Move &up"), WS_VISIBLE or WS_TABSTOP, NTD_UP
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), $OfsCStr("Move &down"), WS_VISIBLE or WS_TABSTOP, NTD_DOWN
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), $OfsCStr("R&eset"), WS_VISIBLE or WS_TABSTOP, NTD_RESET
    OCall xsi.AddControl, $OfsCStr("OAC_NeoButton"), $OfsCStr("Close"), \
                          WS_VISIBLE or WS_TABSTOP or BS_DEFPUSHBUTTON, IDCANCEL
    OCall xsi.AddControl, $OfsCStr("OAC_NeoLabel"), $OfsCStr("Separator"), 0, NTD_SEPARATOR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Layout
; Purpose:    Arrange the controls.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.Layout, uses xbx xdi xsi
  local WRect:RECT, sdMargin:SDWORD, sdGap:SDWORD, sdList:SDWORD, sdTop:SDWORD, sdHeight:SDWORD
  local sdX:SDWORD, sdLine:SDWORD

  SetObject xsi
  .if [xsi].hTools != 0
    OCall xsi.Measure                                   ;The DPI may have changed
    OCall xsi.GetWorkRect, addr WRect
    mov sdMargin, $32($OCall(xsi.Scale, NTD_MARGIN))
    mov sdGap, $32($OCall(xsi.Scale, NTD_GAP))
    mov sdList, $32($OCall(xsi.Scale, NTD_LIST_WIDTH))
    OCall xsi.Scale, 2
    add eax, WRect.top
    add eax, sdMargin
    add eax, [xsi].sdLblHeight
    mov sdTop, eax
    mov ecx, WRect.bottom
    sub ecx, sdMargin
    sub ecx, eax
    mov sdHeight, ecx
    mov eax, WRect.top
    add eax, sdMargin
    mov sdLine, eax

    ;Available buttons
    OCall xsi.Place, NTD_LABEL_ALL, sdMargin, sdLine, sdList, [xsi].sdLblHeight
    OCall xsi.Place, NTD_LIST_ALL, sdMargin, sdTop, sdList, sdHeight
    ;Add, Remove in the middle
    mov eax, sdMargin
    add eax, sdList
    add eax, sdGap
    mov sdX, eax
    mov ebx, sdHeight
    sar ebx, 1
    add ebx, sdTop
    sub ebx, [xsi].sdBtnHeight
    OCall xsi.Place, NTD_ADD, sdX, ebx, [xsi].sdMidWidth, [xsi].sdBtnHeight
    add ebx, [xsi].sdBtnHeight
    OCall xsi.Place, NTD_REMOVE, sdX, ebx, [xsi].sdMidWidth, [xsi].sdBtnHeight
    ;Buttons of the toolbar
    mov eax, [xsi].sdMidWidth
    add eax, sdGap
    add sdX, eax
    OCall xsi.Place, NTD_LABEL_BAR, sdX, sdLine, sdList, [xsi].sdLblHeight
    OCall xsi.Place, NTD_LIST_BAR, sdX, sdTop, sdList, sdHeight
    ;Other buttons
    mov eax, sdList
    add eax, sdGap
    add sdX, eax
    mov ebx, sdTop
    OCall xsi.Place, NTD_UP, sdX, ebx, [xsi].sdEndWidth, [xsi].sdBtnHeight
    add ebx, [xsi].sdBtnHeight
    OCall xsi.Place, NTD_DOWN, sdX, ebx, [xsi].sdEndWidth, [xsi].sdBtnHeight
    mov ebx, sdTop
    add ebx, sdHeight
    sub ebx, [xsi].sdBtnHeight
    OCall xsi.Place, IDCANCEL, sdX, ebx, [xsi].sdEndWidth, [xsi].sdBtnHeight
    sub ebx, [xsi].sdBtnHeight
    OCall xsi.Place, NTD_RESET, sdX, ebx, [xsi].sdEndWidth, [xsi].sdBtnHeight

    ;Columns: width of the list without its scrollbar
    OCall xsi.Scale, 28
    mov ebx, sdList
    sub ebx, eax
    invoke SendMessage, [xsi].hAll, LVM_SETCOLUMNWIDTH, 0, xbx
    invoke SendMessage, [xsi].hTools, LVM_SETCOLUMNWIDTH, 0, xbx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Measure
; Purpose:    Sizes of the buttons and labels for their texts.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.Measure, uses xbx xsi
  local CtlSize:POINT

  SetObject xsi
  mov ebx, $32($OCall(xsi.Scale, NTD_BUTTON))
  mov [xsi].sdMidWidth, ebx
  mov [xsi].sdEndWidth, ebx
  mov ebx, NTD_ADD
  .while ebx <= NTD_REMOVE
    OCall xsi.GetCtlSize, ebx, addr CtlSize
    mov eax, CtlSize.x
    .if SDWORD ptr eax > [xsi].sdMidWidth
      mov [xsi].sdMidWidth, eax
    .endif
    m2m [xsi].sdBtnHeight, CtlSize.y, eax
    inc ebx
  .endw
  .while ebx <= NTD_RESET
    OCall xsi.GetCtlSize, ebx, addr CtlSize
    mov eax, CtlSize.x
    .if SDWORD ptr eax > [xsi].sdEndWidth
      mov [xsi].sdEndWidth, eax
    .endif
    inc ebx
  .endw
  OCall xsi.GetCtlSize, IDCANCEL, addr CtlSize
  mov eax, CtlSize.x
  .if SDWORD ptr eax > [xsi].sdEndWidth
    mov [xsi].sdEndWidth, eax
  .endif
  OCall xsi.GetCtlSize, NTD_LABEL_ALL, addr CtlSize
  m2m [xsi].sdLblHeight, CtlSize.y, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.MoveTool
; Purpose:    Move the selected button of the toolbar.
; Arguments:  Arg1: -1 = up, 1 = down.
; Return:     Nothing.

Method NeoToolDialog.MoveTool, uses xbx xdi xsi, sdStep:SDWORD
  SetObject xsi
  mov ebx, $32($OCall(xsi.GetSelected, [xsi].hTools))
  .if ebx != -1
    invoke SendMessage, [xsi].hTools, LVM_GETITEMCOUNT, 0, 0
    mov edi, ebx
    add edi, sdStep
    .if SDWORD ptr edi >= 0 && SDWORD ptr edi < eax
      OCall xsi.Notify, TBN_QUERYDELETE, ebx
      .if eax != FALSE
        invoke SendMessage, [xsi].hBar, TB_MOVEBUTTON, xbx, xdi
        OCall xsi.FillBar, edi
        OCall xsi.Changed
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Notify
; Purpose:    Send a notification of the toolbar to its parent.
; Arguments:  Arg1: Notification.
;             Arg2: NMTOOLBAR.iItem.
; Return:     eax = Result.

Method NeoToolDialog.Notify, uses xsi, dCode:DWORD, dItem:DWORD
  local Info:NMTOOLBAR

  SetObject xsi
  invoke MemZero, addr Info, sizeof(NMTOOLBAR)
  m2m Info.iItem, dItem, eax
  OCall [xsi].pBar::NeoToolbar.SendNotify, addr Info, dCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.OnCommand
; Purpose:    Event procedure for WM_COMMAND message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolDialog.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  movzx eax, wParam.DOUBLEWORD.LoWrd
  .if eax == NTD_ADD
    OCall xsi.AddTool
  .elseif eax == NTD_REMOVE
    OCall xsi.RemoveTool
  .elseif eax == NTD_UP
    OCall xsi.MoveTool, -1
  .elseif eax == NTD_DOWN
    OCall xsi.MoveTool, 1
  .elseif eax == NTD_RESET
    OCall xsi.ResetTools
  .elseif eax == IDCANCEL
    OCall xsi.EndDlg, IDCANCEL
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.OnNotify
; Purpose:    Event procedure for WM_NOTIFY message.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method NeoToolDialog.OnNotify, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  ANNOTATION use:wParam
  SetObject xsi
  mov xbx, lParam
  .if [xsi].dFilling == 0
    .if [xbx].NMHDR.code == LVN_ITEMCHANGED
      OCall xsi.UpdateButtons
    .elseif [xbx].NMHDR.code == NM_DBLCLK
      mov xax, [xbx].NMHDR.hwndFrom
      .if xax == [xsi].hAll
        OCall xsi.AddTool
      .elseif xax == [xsi].hTools
        OCall xsi.RemoveTool
      .endif
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.Place
; Purpose:    Set the position of a control.
; Arguments:  Arg1: Control ID.
;             Arg2-5: x, y, width, height.
; Return:     Nothing.

Method NeoToolDialog.Place,, dID:DWORD, sdX:SDWORD, sdY:SDWORD, sdWidth:SDWORD, sdHeight:SDWORD
  SetObject xcx
  invoke GetDlgItem, [xcx].hWnd, dID
  .if xax != 0
    invoke SetWindowPos, xax, NULL, sdX, sdY, sdWidth, sdHeight, SWP_NOZORDER or SWP_NOACTIVATE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.ReadTools
; Purpose:    Ask the parent for all available buttons. Those on the toolbar that it doesn't know are added.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.ReadTools, uses xbx xdi xsi
  local Info:NMTOOLBAR, cText[NEO_TOOL_TEXT]:CHR, dCount:DWORD, dFound:DWORD
  local pTool:POINTER

  SetObject xsi
  OCall [xsi].Tools::DataCollection.DisposeAll
  xor ebx, ebx
  .while ebx < 1000
    invoke MemZero, addr Info, sizeof(NMTOOLBAR)
    mov cText[0], 0
    mov Info.iItem, ebx
    lea xax, cText
    mov Info.pszText, xax
    mov Info.cchText, NTD_TEXT
    OCall [xsi].pBar::NeoToolbar.SendNotify, addr Info, TBN_GETBUTTONINFO
    .break .if eax == FALSE
    .if !(Info.tbButton.fsStyle & BTNS_SEP)
      MemAlloc sizeof(NEO_TOOL_ENTRY), MEM_INIT_ZERO
      .break .if xax == NULL
      mov xdi, xax
      invoke MemClone, addr [xdi].NEO_TOOL_ENTRY.Button, addr Info.tbButton, sizeof(TBBUTTON)
      .if Info.pszText != NULL
        invoke StrCCopy, addr [xdi].NEO_TOOL_ENTRY.cText, Info.pszText, NTD_TEXT - 1
      .endif
      OCall [xsi].Tools::DataCollection.Insert, xdi
    .endif
    inc ebx
  .endw

  ;Buttons of the toolbar
  invoke SendMessage, [xsi].hBar, TB_BUTTONCOUNT, 0, 0
  mov dCount, eax
  xor ebx, ebx
  .while ebx < dCount
    invoke SendMessage, [xsi].hBar, TB_GETBUTTON, xbx, addr Info.tbButton
    .if !(Info.tbButton.fsStyle & BTNS_SEP)
      mov dFound, FALSE
      xor edi, edi
      .while edi < [xsi].Tools.dCount
        OCall [xsi].Tools::DataCollection.ItemAt, edi
        mov ecx, Info.tbButton.idCommand
        .if [xax].NEO_TOOL_ENTRY.Button.idCommand == ecx
          mov dFound, TRUE
          .break
        .endif
        inc edi
      .endw
      .if dFound == FALSE
        MemAlloc sizeof(NEO_TOOL_ENTRY), MEM_INIT_ZERO
        .break .if xax == NULL
        mov xdi, xax
        invoke MemClone, addr [xdi].NEO_TOOL_ENTRY.Button, addr Info.tbButton, sizeof(TBBUTTON)
        OCall [xsi].pBar::NeoToolbar.GetButton, ebx
        mov pTool, xax
        OCall [xsi].pBar::NeoToolbar.GetButtonText, pTool, addr cText
        invoke StrCCopy, addr [xdi].NEO_TOOL_ENTRY.cText, addr cText, NTD_TEXT - 1
        OCall [xsi].Tools::DataCollection.Insert, xdi
      .endif
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.RemoveTool
; Purpose:    Remove the selected button from the toolbar.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.RemoveTool, uses xbx xdi xsi
  SetObject xsi
  mov ebx, $32($OCall(xsi.GetSelected, [xsi].hTools))
  .if ebx != -1
    OCall xsi.Notify, TBN_QUERYDELETE, ebx
    .if eax != FALSE
      mov edi, $32($OCall(xsi.GetSelected, [xsi].hAll))
      invoke SendMessage, [xsi].hBar, TB_DELETEBUTTON, xbx, 0
      OCall xsi.FillAll, edi
      OCall xsi.FillBar, ebx
      OCall xsi.Changed
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.ResetTools
; Purpose:    Let the parent restore the buttons of the toolbar.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.ResetTools, uses xbx xsi
  SetObject xsi
  mov ebx, $32($OCall(xsi.Notify, TBN_RESET, 0))
  OCall xsi.FillAll, 0
  OCall xsi.FillBar, -1
  OCall xsi.Changed
  .if ebx & TBNRF_ENDCUSTOMIZE
    OCall xsi.EndDlg, IDCANCEL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.SelectRow
; Purpose:    Select a row of a list.
; Arguments:  Arg1: List HANDLE.
;             Arg2: Index or -1.
; Return:     Nothing.

Method NeoToolDialog.SelectRow, uses xbx, hList:HWND, sdIndex:SDWORD
  local Item:LVITEM

  mov ebx, sdIndex
  .if ebx != -1
    mov Item.stateMask, LVIS_SELECTED or LVIS_FOCUSED
    mov Item.state, LVIS_SELECTED or LVIS_FOCUSED
    invoke SendMessage, hList, LVM_SETITEMSTATE, xbx, addr Item
    invoke SendMessage, hList, LVM_ENSUREVISIBLE, xbx, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolDialog.UpdateButtons
; Purpose:    Enable the buttons that can be used.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolDialog.UpdateButtons, uses xbx xdi xsi
  local dEnable:DWORD

  SetObject xsi
  mov ebx, $32($OCall(xsi.GetSelected, [xsi].hTools))
  invoke SendMessage, [xsi].hTools, LVM_GETITEMCOUNT, 0, 0
  mov edi, eax

  m2z dEnable
  OCall xsi.GetSelected, [xsi].hAll
  .if eax != -1
    mov dEnable, TRUE
  .endif
  invoke GetDlgItem, [xsi].hWnd, NTD_ADD
  invoke EnableWindow, xax, dEnable

  m2z dEnable
  .if ebx != -1
    mov dEnable, TRUE
  .endif
  invoke GetDlgItem, [xsi].hWnd, NTD_REMOVE
  invoke EnableWindow, xax, dEnable

  m2z dEnable
  .if ebx != -1 && ebx != 0
    mov dEnable, TRUE
  .endif
  invoke GetDlgItem, [xsi].hWnd, NTD_UP
  invoke EnableWindow, xax, dEnable

  m2z dEnable
  lea eax, [ebx + 1]
  .if ebx != -1 && eax < edi
    mov dEnable, TRUE
  .endif
  invoke GetDlgItem, [xsi].hWnd, NTD_DOWN
  invoke EnableWindow, xax, dEnable

  ;A disabled button can't keep the keyboard focus
  invoke GetFocus
  mov xbx, xax
  .if xax == 0
    invoke SetFocus, [xsi].hTools
  .else
    invoke IsWindowEnabled, xbx
    .if eax == FALSE
      invoke SetFocus, [xsi].hTools
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  NeoToolDialogProc
; Purpose:    Window procedure of the class "OAC_NeoToolDialog", see NeoToolLink.

NeoToolDialogProc proc hWnd:HWND, uMsg:DWORD, wParam:WPARAM, lParam:LPARAM
  .if uMsg == WM_NEO_CUSTOMIZE
    DCall NULL::NeoToolDialog.Customize, HWND ptr wParam
    xor eax, eax
    ret
  .endif
  invoke DefWindowProc, hWnd, uMsg, wParam, lParam
  ret
NeoToolDialogProc endp

; --------------------------------------------------------------------------------------------------
; Method:     NeoToolLink.Startup
; Purpose:    Register the window class.
; Arguments:  None.
; Return:     Nothing.

Method NeoToolLink.Startup
  DCall NULL::NeoControl.RegisterClass, offset szNeoToolDialogClass, offset NeoToolDialogProc
MethodEnd

endif
