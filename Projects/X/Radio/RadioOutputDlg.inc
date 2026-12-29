; ==================================================================================================
; Title:      RadioOutputDlg.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm dialog of Radio to select the sound devices.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - The dialog is modeless, like the equalizer. A change is heard at once.
;             - The TVs and speakers with Google Cast follow after the sound devices. Either one of them
;               or the sound devices play, see Application.OnCastSelect.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     RadioOutputDlg
; Purpose:    Output dialog. Usage: Init, Open, ShowStatus, Done.

Object RadioOutputDlg,, DialogModeless
  RedefineMethod    CtlsSet
  RedefineMethod    Init,           POINTER, HWND, POINTER, POINTER  ;-> Owner, parent, -> output, -> HWND
  StaticMethod      GetCast,        DWORD                       ;Row
  StaticMethod      GetItem,        DWORD                       ;Row
  StaticMethod      ShowSearch
  StaticMethod      CastText,       DWORD, PSTRING              ;Index, -> buffer
  StaticMethod      SetText,        DWORD, PSTRING              ;Control ID, -> text
  RedefineMethod    OnCommand,      WPARAM, LPARAM
  RedefineMethod    OnDestroy,      WPARAM, LPARAM
  StaticMethod      Open
  StaticMethod      ShowStatus
  StaticMethod      ShowVolume
  StaticMethod      StateText,      POINTER, PSTRING            ;-> OUT_ITEM, -> buffer

  VirtualEvent      OnDpiChanged,   WM_DPICHANGED
  VirtualEvent      OnLayout,       WM_APP_LAYOUT
  VirtualEvent      OnHScroll,      WM_HSCROLL
  VirtualEvent      OnNotify,       WM_NOTIFY

  DefineVariable    pOutput,        POINTER,    NULL            ;-> RadioOutput
  DefineVariable    pCast,          POINTER,    NULL            ;-> RadioCast
  DefineVariable    hList,          HWND,       0
  DefineVariable    dFilling,       DWORD,      FALSE
  DefineVariable    dWidth,         DWORD,      0               ;Width of the list with these columns
ObjectEnd


PlaceBeside       proto :HWND, :HWND

.const
OutRows           dw    IDC_OUT_LBL_VOLUME, IDC_OUT_VOLUME or ROW_ELASTIC, 0  ;See AppTrRow
                  dw    IDC_OUT_SEARCH or ROW_ELASTIC, IDC_OUT_AGAIN, 0
                  dw    IDC_OUT_LBL_ADDRESS, IDC_OUT_ADDRESS, IDC_OUT_ADD, 0, 0

.code
; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.CtlsSet
; Purpose:    Prepare the controls.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutputDlg.CtlsSet, uses xbx xdi xsi
  local LvCol:LVCOLUMN, LvItem:LVITEM

  SetObject xsi
  invoke DlgTouch, [xsi].hWnd, DT_OUT
  invoke AppTrDialog, [xsi].hWnd, offset OutRows
  mov [xsi].dWidth, 0
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_OUT_LIST)
  mov [xsi].hList, xbx
  invoke SetWindowTheme, xbx, $OfsCStr("Explorer"), NULL
  invoke SendMessage, xbx, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, \
                      LVS_EX_FULLROWSELECT or LVS_EX_DOUBLEBUFFER or LVS_EX_CHECKBOXES
  invoke MarksSetList, xbx
  mov LvCol.mask_, LVCF_TEXT or LVCF_WIDTH
  mov LvCol.cx_, 100
  invoke AppTrStr, $OfsCStr("Device")
  mov LvCol.pszText, xax
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 0, addr LvCol
  invoke AppTrStr, $OfsCStr("State")
  mov LvCol.pszText, xax
  invoke SendMessage, xbx, LVM_INSERTCOLUMN, 1, addr LvCol
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_VOLUME, TBM_SETRANGEMIN, FALSE, 0
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_VOLUME, TBM_SETRANGEMAX, FALSE, 100
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_VOLUME, TBM_SETPAGESIZE, 0, 10
  mov xcx, [xsi].pOutput
  OCall xcx::RadioOutput.Refresh
  mov xcx, [xsi].pCast
  OCall xcx::RadioCast.Search
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_ADDRESS, EM_LIMITTEXT, 15, 0
  OCall xsi.ShowStatus
  invoke SendMessage, xbx, LVM_GETITEMCOUNT, 0, 0
  .if eax != 0
    mov [xsi].dFilling, TRUE
    mov LvItem.state, LVIS_SELECTED or LVIS_FOCUSED
    mov LvItem.stateMask, LVIS_SELECTED or LVIS_FOCUSED
    invoke SendMessage, xbx, LVM_SETITEMSTATE, 0, addr LvItem
    mov [xsi].dFilling, FALSE
  .endif
  OCall xsi.ShowVolume
  invoke PlaceBeside, [xsi].hWnd, [xsi].hParent
  invoke SetFocus, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.GetItem
; Purpose:    Return the device of a row.
; Arguments:  Arg1: Row.
; Return:     xax -> OUT_ITEM or NULL.

Method RadioOutputDlg.GetItem, uses xsi, dRow:DWORD
  SetObject xsi
  mov xcx, [xsi].pOutput
  mov eax, dRow
  .if eax < [xcx].$Obj(RadioOutput).dCount
    imul eax, eax, sizeof(OUT_ITEM)
    add xax, [xcx].$Obj(RadioOutput).pItems
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.GetCast
; Purpose:    Return the TV of a row.
; Arguments:  Arg1: Row.
; Return:     eax = Index for RadioCast, -1 = no TV.

Method RadioOutputDlg.GetCast, uses xsi, dRow:DWORD
  SetObject xsi
  mov xcx, [xsi].pOutput
  mov xdx, [xsi].pCast
  mov eax, dRow
  sub eax, [xcx].$Obj(RadioOutput).dCount
  .if SDWORD ptr eax < 0 || eax >= [xdx].$Obj(RadioCast).dCount
    mov eax, -1
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.SetText
; Purpose:    Set the text of a control if it is different.
; Arguments:  Arg1: Control ID.
;             Arg2: -> Text.
; Return:     Nothing.

Method RadioOutputDlg.SetText, uses xsi, dID:DWORD, pText:PSTRING
  local cOld[2*MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov pText, $invoke(AppTrStr, pText)
  invoke GetDlgItemText, [xsi].hWnd, dID, addr cOld, lengthof(cOld)
  invoke StrComp, addr cOld, pText
  .if eax != 0
    invoke SetDlgItemText, [xsi].hWnd, dID, pText
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.ShowSearch
; Purpose:    Show the state of the search and what the volume changes.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutputDlg.ShowSearch, uses xbx xdi xsi
  local cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xdi, [xsi].pCast
  assume xdi:ptr $Obj(RadioCast)
  .if [xdi].dSearching != FALSE
    OCall xsi.SetText, IDC_OUT_SEARCH, $OfsCStr("Searching for TVs with Google Cast...")
  .elseif [xdi].dSearched != FALSE
    xor ebx, ebx
    mov ecx, [xdi].dCount
    lea xdx, [xdi].Items
    .while ecx != 0
      .if [xdx].CAST_DEVICE.dFound != FALSE
        inc ebx
      .endif
      add xdx, sizeof(CAST_DEVICE)
      dec ecx
    .endw
    .if ebx == 0
      OCall xsi.SetText, IDC_OUT_SEARCH, $OfsCStr("No TV found. It must be on and in the same network.")
    .else
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("TVs and speakers with Google Cast: %u"))
      invoke wsprintf, addr cText, pTrFormat, ebx
      OCall xsi.SetText, IDC_OUT_SEARCH, addr cText
    .endif
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_OUT_AGAIN
  xor edx, edx
  .if [xdi].dSearching == FALSE
    inc edx
  .endif
  invoke EnableWindow, xax, edx
  .if [xdi].dSelected == FALSE
    OCall xsi.SetText, IDC_OUT_HINT, $OfsCStr("The volume in the main window changes all devices together.")
  .else
    OCall xsi.SetText, IDC_OUT_HINT, $OfsCStr("The TV plays by itself, the PC is silent. The volume is that of the TV. No equalizer and no spectrum there.")
  .endif
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.CastText
; Purpose:    Describe the state of a TV.
; Arguments:  Arg1: Index.
;             Arg2: -> Buffer for MAX_NAME_CHARS characters.
; Return:     Nothing.

Method RadioOutputDlg.CastText, uses xdi xsi, dIndex:DWORD, pBuffer:PSTRING
  SetObject xsi
  mov xdi, [xsi].pCast
  assume xdi:ptr $Obj(RadioCast)
  mov eax, dIndex
  imul ecx, eax, sizeof(CAST_DEVICE)
  .if [xdi].dSelected == FALSE || eax != [xdi].dIndex
    .if [xdi].Items[xcx].dFound != FALSE
      lea xdx, $OfsCStr("TV")
    .elseif [xdi].dSearching != FALSE || [xdi].dSearched == FALSE
      lea xdx, $OfsCStr("TV, searching...")
    .else
      lea xdx, $OfsCStr("TV, not found")
    .endif
  .elseif [xdi].dRetry != FALSE
    lea xdx, $OfsCStr("TV, connecting again...")
  .elseif [xdi].dPlay == CP_PAUSED
    lea xdx, $OfsCStr("TV, paused")
  .elseif [xdi].dPlay >= CP_BUFFERING
    lea xdx, $OfsCStr("TV, playing")
  .elseif [xdi].dPlay != CP_NONE
    lea xdx, $OfsCStr("TV, starting...")
  .elseif [xdi].dKnown != FALSE
    lea xdx, $OfsCStr("TV, connected")
  .elseif [xdi].pJob != NULL
    lea xdx, $OfsCStr("TV, connecting...")
  .else
    lea xdx, $OfsCStr("TV, selected")
  .endif
  assume xdi:NOTHING
  invoke AppTrCopy, pBuffer, xdx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.Init
; Purpose:    Initialize the object. The dialog is not shown yet.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Parent window HANDLE.
;             Arg3: -> RadioOutput.
;             Arg4: -> HWND of the active modeless dialog, see WinApp.
; Return:     Nothing.

Method RadioOutputDlg.Init, uses xsi, pOwner:POINTER, hParentWnd:HWND, pRadioOutput:POINTER, pActDlg:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner, hParentWnd, IDD_DLG_OUT, pActDlg
  m2m [xsi].pOutput, pRadioOutput, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.OnCommand
; Purpose:    Event procedure for WM_COMMAND.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioOutputDlg.OnCommand, uses xsi, wParam:WPARAM, lParam:LPARAM
  local cText[32]:CHR

  SetObject xsi
  mov xax, wParam
  .if ax == IDCANCEL                                    ;Close, Esc
    OCall xsi.DestroyDialog, 0
  .elseif ax == IDC_OUT_AGAIN
    mov xcx, [xsi].pCast
    OCall xcx::RadioCast.Search
    OCall xsi.ShowStatus
  .elseif ax == IDC_OUT_ADD
    invoke GetDlgItemText, [xsi].hWnd, IDC_OUT_ADDRESS, addr cText, lengthof(cText)
    mov xcx, [xsi].pCast
    OCall xcx::RadioCast.AddAddress, addr cText
    .if eax == -1
      OCall xsi.SetText, IDC_OUT_SEARCH, $OfsCStr("An address of your network, like 192.168.1.20")
    .else
      invoke SetDlgItemText, [xsi].hWnd, IDC_OUT_ADDRESS, $OfsCStr("")
      OCall xsi.ShowStatus
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.OnDestroy
; Purpose:    Event procedure for WM_DESTROY.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method RadioOutputDlg.OnDestroy, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  m2z [xsi].hList
  ACall xsi.OnDestroy, wParam, lParam
  m2z [xsi].hPrvActiveDlg                               ;Ready for the next Open
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.OnHScroll
; Purpose:    Event procedure for WM_HSCROLL: volume of the selected device.
; Arguments:  Arg1: First message parameter.
;             Arg2: Slider HANDLE.
; Return:     eax = Zero.

Method RadioOutputDlg.OnHScroll, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED
  mov edi, eax
  OCall xsi.GetCast, edi
  .if eax != -1                                         ;The main window shows it, too
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_VOLUME, TBM_GETPOS, 0, 0
    mov ebx, eax
    invoke SendDlgItemMessage, [xsi].hParent, IDC_VOLUME, TBM_SETPOS, TRUE, xbx
    invoke GetDlgItem, [xsi].hParent, IDC_VOLUME
    invoke SendMessage, [xsi].hParent, WM_HSCROLL, TB_THUMBTRACK, xax
    OCall xsi.ShowVolume
    xor eax, eax
    ExitMethod
  .endif
  OCall xsi.GetItem, edi
  .if xax != NULL
    mov xbx, xax
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_VOLUME, TBM_GETPOS, 0, 0
    .if eax <= 100
      mov [xbx].OUT_ITEM.dVolume, eax
      mov xcx, [xsi].pOutput
      OCall xcx::RadioOutput.ApplyVolume, [xcx].$Obj(RadioOutput).dVolume
      OCall xsi.ShowVolume
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.OnNotify
; Purpose:    Event procedure for WM_NOTIFY: check box or selection of the list.
; Arguments:  Arg1: First message parameter.
;             Arg2: -> NMHDR.
; Return:     eax = Zero.

Method RadioOutputDlg.OnNotify, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dCheck:DWORD, dTV:DWORD

  SetObject xsi
  mov xbx, lParam
  .if [xbx].NMHDR.idFrom == IDC_OUT_LIST && [xbx].NMHDR.code == LVN_ITEMCHANGED && [xsi].dFilling == FALSE
    mov eax, [xbx].NMLISTVIEW.uNewState
    xor eax, [xbx].NMLISTVIEW.uOldState
    .if eax & LVIS_STATEIMAGEMASK
      mov ecx, [xbx].NMLISTVIEW.uNewState
      shr ecx, 12
      dec ecx
      and ecx, 1
      mov dCheck, ecx
      mov xcx, [xsi].pCast
      m2m dTV, [xcx].$Obj(RadioCast).dSelected, eax
      OCall xsi.GetCast, [xbx].NMLISTVIEW.iItem
      .if eax != -1                                     ;On: this TV, off: back to the PC
        .if dCheck == FALSE
          mov eax, -1
        .endif
        mov edi, eax                                    ;Zero extended, OnCastSelect uses 32 bits
        invoke PostMessage, [xsi].hParent, WM_CAST_SELECT, xdi, 0
        xor eax, eax
        ExitMethod
      .endif
      OCall xsi.GetItem, [xbx].NMLISTVIEW.iItem
      .if xax != NULL && dTV != FALSE
        .if dCheck != FALSE                             ;From the TV to this device
          mov xdi, xax
          mov xcx, [xsi].pOutput
          mov edx, [xcx].$Obj(RadioOutput).dCount
          mov xcx, [xcx].$Obj(RadioOutput).pItems
          .while edx != 0
            m2z [xcx].OUT_ITEM.dWanted
            add xcx, sizeof(OUT_ITEM)
            dec edx
          .endw
          mov [xdi].OUT_ITEM.dWanted, TRUE
          mov xcx, [xsi].pOutput
          OCall xcx::RadioOutput.Refresh
          invoke PostMessage, [xsi].hParent, WM_CAST_SELECT, -1, 0
        .endif
      .elseif xax != NULL
        mov ecx, [xbx].NMLISTVIEW.uNewState
        shr ecx, 12
        dec ecx                                         ;1 = not checked, 2 = checked
        and ecx, 1
        .if ecx != [xax].OUT_ITEM.dWanted
          mov [xax].OUT_ITEM.dWanted, ecx
          mov xcx, [xsi].pOutput
          OCall xcx::RadioOutput.Refresh
          OCall xsi.ShowStatus
        .endif
      .endif
    .else
      OCall xsi.ShowVolume
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    RadioOutputDlg.OnDpiChanged, RadioOutputDlg.OnLayout
; Purpose:    Event procedures for WM_DPICHANGED and WM_APP_LAYOUT. The dialog manager scales the
;             controls after WM_DPICHANGED, the rest follows later.
; Arguments:  Not used.
; Return:     eax = Zero.

Method RadioOutputDlg.OnDpiChanged, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke PostMessage, [xsi].hWnd, WM_APP_LAYOUT, 0, 0
  xor eax, eax
MethodEnd

Method RadioOutputDlg.OnLayout, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke MarksReset, [xsi].hWnd
  invoke AppTrRows, [xsi].hWnd, offset OutRows
  mov [xsi].dWidth, 0                                   ;New widths of the columns
  invoke MarksSetList, [xsi].hList
  OCall xsi.ShowStatus
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_ALLCHILDREN
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.Open
; Purpose:    Show the dialog or bring it to the front.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutputDlg.Open, uses xsi
  SetObject xsi
  .if [xsi].hWnd == 0
    OCall xsi.Show
  .else
    invoke SetForegroundWindow, [xsi].hWnd
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  PlaceBeside
; Purpose:    Place the dialog beside the main window: left, right or, if there is no room, over it.
; Arguments:  Arg1: Dialog HANDLE.
;             Arg2: Main window HANDLE.
; Return:     Nothing.

PlaceBeside proc uses xbx xdi hDialog:HWND, hMain:HWND
  local Rct:RECT, PRect:RECT, Info:MONITORINFO

  invoke GetWindowRect, hDialog, addr Rct
  invoke GetWindowRect, hMain, addr PRect
  mov ebx, Rct.right
  sub ebx, Rct.left                                     ;ebx = width
  mov Info.cbSize, sizeof(Info)
  invoke MonitorFromWindow, hMain, MONITOR_DEFAULTTONEAREST
  mov xcx, xax
  invoke GetMonitorInfo, xcx, addr Info
  .if eax != FALSE
    mov edi, PRect.left
    sub edi, ebx
    .if SDWORD ptr edi < Info.rcWork.left
      mov edi, PRect.right
      mov eax, edi
      add eax, ebx
      .if SDWORD ptr eax > Info.rcWork.right
        mov edi, PRect.left
        add edi, PRect.right
        sub edi, ebx
        sar edi, 1
      .endif
    .endif
    invoke MoveWindowVisible, hDialog, edi, PRect.top
  .endif
  ret
PlaceBeside endp

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.ShowStatus
; Purpose:    Show all devices, check boxes and states. Only changes what is different.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutputDlg.ShowStatus, uses xbx xdi xsi
  local LvItem:LVITEM, cText[MAX_NAME_CHARS]:CHR, cOld[MAX_NAME_CHARS]:CHR, Rct:RECT, dState:DWORD
  local pText:PSTRING, dCast:DWORD

  SetObject xsi
  .if [xsi].hWnd == 0 || [xsi].hList == 0
    ExitMethod
  .endif
  invoke GetClientRect, [xsi].hList, addr Rct
  .if dTouchDpi != 0                                    ;Always room for the wide scroll bar
    invoke GetWindowRect, [xsi].hList, addr Rct
    invoke BarSpace, 0
    add eax, 6
    add eax, Rct.left
    sub Rct.right, eax
  .endif
  mov eax, Rct.right
  .if eax != [xsi].dWidth                               ;New, or the scaling has changed
    mov [xsi].dWidth, eax
    imul eax, eax, 62
    xor edx, edx
    mov ecx, 100
    div ecx
    mov edi, eax
    invoke SendMessage, [xsi].hList, LVM_SETCOLUMNWIDTH, 0, edi
    mov eax, Rct.right
    sub eax, edi
    mov edi, eax
    invoke SendMessage, [xsi].hList, LVM_SETCOLUMNWIDTH, 1, edi
  .endif

  mov [xsi].dFilling, TRUE
  xor edi, edi
  .while TRUE
    OCall xsi.GetItem, edi
    mov xbx, xax
    OCall xsi.GetCast, edi
    mov dCast, eax
    .break .if xbx == NULL && eax == -1
    mov xcx, [xsi].pCast
    .if xbx != NULL
      lea xdx, [xbx].OUT_ITEM.cName
      mov eax, [xbx].OUT_ITEM.dWanted
      .if [xcx].$Obj(RadioCast).dSelected != FALSE
        xor eax, eax                                    ;The PC is silent
      .endif
    .else
      imul edx, eax, sizeof(CAST_DEVICE)
      lea xdx, [xcx].$Obj(RadioCast).Items[xdx].cName
      .if eax == [xcx].$Obj(RadioCast).dIndex && [xcx].$Obj(RadioCast).dSelected != FALSE
        mov eax, TRUE
      .else
        xor eax, eax
      .endif
    .endif
    mov pText, xdx
    mov dState, eax
    mov pText, $invoke(AppTrName, pText)
    invoke SendMessage, [xsi].hList, LVM_GETITEMCOUNT, 0, 0
    .if eax <= edi
      mov LvItem.mask_, LVIF_TEXT
      mov LvItem.iItem, edi
      mov LvItem.iSubItem, 0
      m2m LvItem.pszText, pText, xax
      invoke SendMessage, [xsi].hList, LVM_INSERTITEM, 0, addr LvItem
    .else                                               ;A new sound device moves the TVs
      mov LvItem.iSubItem, 0
      lea xax, cOld
      mov LvItem.pszText, xax
      mov LvItem.cchTextMax, lengthof(cOld)
      mov cOld[0], 0
      invoke SendMessage, [xsi].hList, LVM_GETITEMTEXT, edi, addr LvItem
      invoke StrComp, addr cOld, pText
      .if eax != 0
        m2m LvItem.pszText, pText, xax
        invoke SendMessage, [xsi].hList, LVM_SETITEMTEXT, edi, addr LvItem
      .endif
    .endif
    ;Check box
    mov eax, dState
    inc eax
    shl eax, 12
    mov dState, eax
    invoke SendMessage, [xsi].hList, LVM_GETITEMSTATE, edi, LVIS_STATEIMAGEMASK
    .if eax != dState
      m2m LvItem.state, dState, eax
      mov LvItem.stateMask, LVIS_STATEIMAGEMASK
      invoke SendMessage, [xsi].hList, LVM_SETITEMSTATE, edi, addr LvItem
    .endif
    ;State
    .if xbx == NULL
      OCall xsi.CastText, dCast, addr cText
    .else
      mov xcx, [xsi].pCast
      .if [xcx].$Obj(RadioCast).dSelected != FALSE && [xbx].OUT_ITEM.dState != OUT_MISSING
        m2z cText[0]
      .else
        OCall xsi.StateText, xbx, addr cText
      .endif
    .endif
    mov LvItem.iSubItem, 1
    lea xax, cOld
    mov LvItem.pszText, xax
    mov LvItem.cchTextMax, lengthof(cOld)
    mov cOld[0], 0
    invoke SendMessage, [xsi].hList, LVM_GETITEMTEXT, edi, addr LvItem
    invoke StrComp, addr cOld, addr cText
    .if eax != 0
      lea xax, cText
      mov LvItem.pszText, xax
      invoke SendMessage, [xsi].hList, LVM_SETITEMTEXT, edi, addr LvItem
    .endif
    inc edi
  .endw
  mov [xsi].dFilling, FALSE
  OCall xsi.ShowSearch
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.ShowVolume
; Purpose:    Show the volume of the selected device.
; Arguments:  None.
; Return:     Nothing.

Method RadioOutputDlg.ShowVolume, uses xbx xdi xsi
  local cText[16]:CHR

  SetObject xsi
  .if [xsi].hList == 0
    ExitMethod
  .endif
  invoke SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED
  mov ebx, eax
  OCall xsi.GetItem, ebx
  .if xax != NULL
    mov edi, [xax].OUT_ITEM.dVolume
  .else
    OCall xsi.GetCast, ebx
    mov edi, -1                                         ;edi = volume, -1 = not known
    mov xcx, [xsi].pCast
    assume xcx:ptr $Obj(RadioCast)
    .if eax != -1 && eax == [xcx].dIndex && [xcx].dSelected != FALSE && [xcx].dFixed == FALSE
      mov edi, [xcx].sdWanted
      .if edi == -1
        mov edi, [xcx].sdLevel
      .endif
    .endif
    assume xcx:NOTHING
  .endif
  invoke GetDlgItem, [xsi].hWnd, IDC_OUT_VOLUME
  xor edx, edx
  .if edi != -1
    inc edx
  .endif
  invoke EnableWindow, xax, edx
  m2z cText[0]
  .if edi != -1
    invoke wsprintf, addr cText, $OfsCStr("%u%%"), edi
    invoke SendDlgItemMessage, [xsi].hWnd, IDC_OUT_VOLUME, TBM_SETPOS, TRUE, xdi
  .endif
  invoke SetDlgItemText, [xsi].hWnd, IDC_OUT_PERCENT, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioOutputDlg.StateText
; Purpose:    Describe the state of a device.
; Arguments:  Arg1: -> OUT_ITEM.
;             Arg2: -> Buffer for MAX_NAME_CHARS characters.
; Return:     Nothing.

Method RadioOutputDlg.StateText, uses xbx xdi xsi, pItem:POINTER, pBuffer:PSTRING
  local sdDelay:SDWORD

  SetObject xsi
  mov xbx, pItem
  mov xdi, [xsi].pOutput
  assume xdi:ptr $Obj(RadioOutput)
  mov eax, [xbx].OUT_ITEM.dState
  .if eax == OUT_ON || eax == OUT_FALLBACK
    .if [xdi].hMain == 0
      .if eax == OUT_ON
        invoke AppTrCopy, pBuffer, $OfsCStr("Selected")
      .else
        invoke AppTrCopy, pBuffer, $OfsCStr("Used instead")
      .endif
    .elseif [xbx].OUT_ITEM.hPush != 0
      fld [xbx].OUT_ITEM.r8Delay
      fmul r8Thousand
      fistp sdDelay
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Playing, delay %i ms"))
      invoke wsprintf, pBuffer, pTrFormat, sdDelay
    .elseif eax == OUT_ON
      invoke AppTrCopy, pBuffer, $OfsCStr("Playing")
    .else
      invoke AppTrCopy, pBuffer, $OfsCStr("Playing instead")
    .endif
  .elseif eax == OUT_SAME
    invoke AppTrCopy, pBuffer, $OfsCStr("Is the Windows default")
  .elseif eax == OUT_MISSING
    invoke AppTrCopy, pBuffer, $OfsCStr("Not connected")
  .elseif eax == OUT_FAILED
    .if [xbx].OUT_ITEM.dError == BASS_ERROR_BUSY
      invoke AppTrCopy, pBuffer, $OfsCStr("In use by another program")
    .else
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Does not work (error %i)"))
      invoke wsprintf, pBuffer, pTrFormat, [xbx].OUT_ITEM.dError
    .endif
  .elseif [xbx].OUT_ITEM.dDevice == 0
    invoke AppTrCopy, pBuffer, $OfsCStr("Not connected")
  .else
    mov xcx, pBuffer
    m2z CHR ptr [xcx]
  .endif
  assume xdi:NOTHING
MethodEnd
