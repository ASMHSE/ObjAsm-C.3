; ==================================================================================================
; Title:      RadioMenu.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object, fourth part: menu bar, context menus and keyboard shortcuts.
; Notes:      - Each menu item has the ID of the command. The state of the items is set when a menu
;               opens, see OnInitMenuPopup, so no other code has to know the menus.
;             - Shortcuts like Alt+Q arrive as WM_MENUCHAR, because no control and no menu of the menu
;               bar has this letter.
; ==================================================================================================


.const
;Commands that are not always possible
MenuChecked       dd    IDC_BTN_FIND, IDC_BTN_RESTORE, IDC_BTN_REMOVE, IDC_BTN_MORE, IDC_BTN_ADD, \
                        IDM_SONG_COPY, IDM_SONG_SEARCH, IDM_SORT_4, IDM_SORT_DOWN, IDM_TIMER_MORE, 0
;Letters with Alt, and their commands
MenuKeys          dd    "Q", IDC_BTN_EQ, "R", IDC_BTN_SONGS, "D", IDC_BTN_ADDRESS, "E", IDC_BTN_MORE, "F", IDC_BTN_FIND, \
                        "I", IDC_BTN_REMOVE, "B", IDC_BTN_ABOUT, 0

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.AskAddress
; Purpose:    Let the user type an address and play it.
; Arguments:  None.
; Return:     Nothing.

Method Application.AskAddress, uses xbx xsi
  local Dlg:$Obj(RadioAddress)

  SetObject xsi
  .if [xsi].pModal == NULL
    New Dlg::RadioAddress
    OCall Dlg::RadioAddress.Init, xsi, [xsi].hWnd
    lea xax, [xsi].cAddress
    mov Dlg.pText, xax
    lea xax, Dlg
    mov [xsi].pModal, xax
    OCall Dlg::RadioAddress.Show
    m2z [xsi].pModal
    mov ebx, Dlg.dResult
    OCall Dlg::RadioAddress.Done
    .if ebx != FALSE
      OCall xsi.PlayAddress
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CanDo
; Purpose:    Return if a command of the menus is possible now.
; Arguments:  Arg1: Command ID.
; Return:     eax = TRUE or FALSE.

Method Application.CanDo, uses xbx xsi, dCommand:DWORD
  local cOld[MAX_URL_CHARS]:CHR, cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR, cCode[4]:CHR

  SetObject xsi
  mov eax, dCommand
  .if eax == IDC_BTN_FIND || eax == IDC_BTN_RESTORE || eax == IDC_BTN_REMOVE
    xor ebx, ebx
    .if [xsi].dResults == FALSE && [xsi].pChoice == NULL  ;The station list is visible
      OCall xsi.GetSelected
      .if eax != -1
        .if dCommand == IDC_BTN_RESTORE
          mov ebx, eax
          OCall xsi.ReadEntry, offset szOldAddr, ebx, addr cOld
          xor ebx, ebx
          .if eax != FALSE && cOld[0] != 0
            inc ebx
          .endif
        .else
          inc ebx
        .endif
      .endif
    .endif
  .elseif eax == IDC_BTN_MORE
    xor ebx, ebx
    .if [xsi].dResults == FALSE && [xsi].pChoice == NULL && [xsi].dCompact != FALSE
      inc ebx                                           ;The full view asks for the filter
    .elseif [xsi].dResults == FALSE && [xsi].pChoice == NULL
      OCall xsi.GetFilter, addr cCountry, addr cStyle
      invoke CountryCode, addr cCountry, addr cCode
      .if (cCountry[0] != 0 || cStyle[0] != 0) && (cCountry[0] == 0 || cCode[0] != 0)
        inc ebx
      .endif
    .endif
  .elseif eax == IDC_BTN_ADD
    mov ebx, [xsi].dResults
  .elseif eax == IDM_SONG_COPY || eax == IDM_SONG_SEARCH
    xor ebx, ebx
    .if [xsi].cSong[0] != 0
      inc ebx
    .endif
  .elseif eax == IDM_TIMER_MORE
    xor ebx, ebx
    .if [xsi].StopTimer.dKind != STOP_NONE
      inc ebx
    .endif
  .elseif eax == IDM_SORT_4                             ;The found addresses have only three columns
    xor ebx, ebx
    OCall xsi.CurrentList
    .if [xax].LIST_VIEW.dKind != LV_FOUND
      inc ebx
    .endif
  .elseif eax == IDM_SORT_DOWN
    xor ebx, ebx
    OCall xsi.CurrentList
    .if [xax].LIST_VIEW.sdSort != -1
      inc ebx
    .endif
  .else
    mov ebx, TRUE
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.WillStop
; Purpose:    Return what Enter does with the present focus. Same rules as PlayToggle.
; Arguments:  None.
; Return:     eax = TRUE: it stops. FALSE: it plays.

Method Application.WillStop, uses xbx xsi
  SetObject xsi
  xor ebx, ebx
  .if [xsi].Player.dState != RPS_STOPPED || [xsi].Finder.dActive != FALSE
    inc ebx
    invoke GetFocus
    .if xax == [xsi].hList && [xsi].dResults == FALSE && [xsi].pChoice == NULL
      OCall xsi.GetSelected
      .if eax != -1 && (eax != [xsi].sdLast || [xsi].dPreview != FALSE)
        dec ebx
      .endif
    .elseif xax == [xsi].hResults && [xsi].dResults != FALSE
      OCall xsi.MoreFocused
      .if xax != NULL && xax != [xsi].pPreview
        dec ebx
      .endif
    .endif
  .endif
  .if [xsi].pChoice != NULL                             ;Play means the chosen one
    xor ebx, ebx
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnContextMenu
; Purpose:    Event procedure for WM_CONTEXTMENU: menu of a station.
; Arguments:  Arg1: Window HANDLE.
;             Arg2: Position on the screen, -1 = keyboard.
; Return:     eax = TRUE if handled.

Method Application.OnContextMenu, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local Pnt:POINT, Rct:RECT, HitTest:LVHITTESTINFO, dMenu:DWORD

  SetObject xsi
  mov xbx, wParam
  mov dMenu, 0
  .if xbx == [xsi].hResults                             ;Second popup menu of the resource
    mov dMenu, 1
  .elseif xbx != [xsi].hList
    xor eax, eax
    ExitMethod
  .endif
  mov eax, DWORD ptr lParam
  .if eax == -1
    invoke SendMessage, xbx, LVM_GETNEXTITEM, -1, LVNI_SELECTED
    .if eax != -1
      mov edi, eax
      invoke SendMessage, xbx, LVM_ENSUREVISIBLE, xdi, FALSE
      mov Rct.left, LVIR_LABEL
      invoke SendMessage, xbx, LVM_GETITEMRECT, xdi, addr Rct
      m2m Pnt.x, Rct.left, eax
      m2m Pnt.y, Rct.bottom, eax
      invoke ClientToScreen, xbx, addr Pnt
      mov eax, edi
    .endif
  .else
    movsx ecx, ax
    sar eax, 16
    mov Pnt.x, ecx
    mov Pnt.y, eax
    m2m HitTest.pt.x, Pnt.x, eax
    m2m HitTest.pt.y, Pnt.y, eax
    invoke ScreenToClient, xbx, addr HitTest.pt
    invoke SendMessage, xbx, LVM_HITTEST, 0, addr HitTest
    mov edi, eax
    invoke SendMessage, xbx, LVM_GETHEADER, 0, 0
    mov xcx, xax
    invoke GetWindowRect, xcx, addr Rct
    mov eax, Pnt.y
    .if SDWORD ptr eax < Rct.bottom                     ;The column titles
      mov edi, -1
    .endif
    mov eax, edi
  .endif
  .if eax != -1                                         ;Not beside the stations
    .if [xsi].Menus.hContext != 0
      invoke SetFocus, xbx
      invoke GetSubMenu, [xsi].Menus.hContext, dMenu
      mov xcx, xax
      invoke TrackPopupMenu, xcx, TPM_LEFTALIGN or TPM_RIGHTBUTTON, Pnt.x, Pnt.y, 0, [xsi].hWnd, NULL
    .endif
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnInitMenuPopup
; Purpose:    Event procedure for WM_INITMENUPOPUP: set the state of the items. The functions of
;             Windows ignore items that are not in this menu.
; Arguments:  Arg1: Popup menu HANDLE.
;             Arg2: Not used.
; Return:     eax = Zero.

Method Application.OnInitMenuPopup, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dIcon:DWORD, pKey:PSTRING

  SetObject xsi
  mov xdi, wParam
  lea xbx, MenuChecked
  .while DWORD ptr [xbx] != 0
    OCall xsi.CanDo, DWORD ptr [xbx]
    mov ecx, MF_BYCOMMAND or MF_GRAYED
    .if eax != FALSE
      mov ecx, MF_BYCOMMAND or MF_ENABLED
    .endif
    mov eax, ecx
    invoke EnableMenuItem, xdi, DWORD ptr [xbx], eax
    add xbx, sizeof(DWORD)
  .endw

  OCall xsi.CanDo, IDC_BTN_MORE
  .if eax == FALSE && [xsi].dResults == FALSE
    OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDC_BTN_MORE, \
          $OfsCStr("Find mor&e stations (first choose a country or style)"), NULL, RXI_FIND_STATIONS
  .else
    OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDC_BTN_MORE, $OfsCStr("Find mor&e stations"), \
          $OfsCStr("Alt+E"), RXI_FIND_STATIONS
  .endif
  lea xbx, $OfsCStr("&Play")
  mov dIcon, RXI_PLAY
  .if ([xsi].Player.dState != RPS_STOPPED || [xsi].Finder.dActive != FALSE) && [xsi].pChoice == NULL
    lea xbx, $OfsCStr("Sto&p")
    mov dIcon, RXI_STOP
  .endif
  lea xax, $OfsCStr("Space")
  .if [xsi].dCompact == FALSE
    xor eax, eax
  .endif
  mov pKey, xax
  OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDC_BTN_PLAY, xbx, pKey, dIcon
  OCall xsi.WillStop
  lea xbx, $OfsCStr("&Play")
  mov dIcon, RXI_PLAY
  .if eax != FALSE
    lea xbx, $OfsCStr("Sto&p")
    mov dIcon, RXI_STOP
  .endif
  OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDM_PLAY_THIS, xbx, $OfsCStr("Enter"), dIcon
  .if [xsi].dCompact == FALSE
    OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDM_COMPACT, $OfsCStr("&Compact view"), $OfsCStr("F11"), RXI_COMPACT
  .else
    OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDM_COMPACT, $OfsCStr("&Full view"), $OfsCStr("F11"), RXI_FULL
  .endif
  OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDM_TOUCH, $OfsCStr("To&uch mode"), $OfsCStr("F9"), RXI_TOUCH
  .if [xsi].dTouch != FALSE                             ;A check mark in place of the icon
    OCall [xsi].Menus::RadioXMenu.SetKind, xdi, IDM_TOUCH, MENU_TYPE_CHECK
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .else
    OCall [xsi].Menus::RadioXMenu.SetKind, xdi, IDM_TOUCH, MENU_TYPE_NORMAL
    mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .endif
  invoke CheckMenuItem, xdi, IDM_TOUCH, ebx

  OCall xsi.AutostartGet
  mov ecx, MF_BYCOMMAND or MF_UNCHECKED
  .if eax != FALSE
    mov ecx, MF_BYCOMMAND or MF_CHECKED
  .endif
  mov ebx, ecx
  invoke CheckMenuItem, xdi, IDC_CHK_AUTOSTART, ebx
  mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .if [xsi].dAutoPlay != FALSE
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, xdi, IDC_CHK_AUTOPLAY, ebx
  mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .if [xsi].dOnTop != FALSE
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, xdi, IDM_ONTOP, ebx
  mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .if [xsi].dShowLogo != FALSE
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, xdi, IDM_LOGO, ebx
  OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDC_BTN_MUTE, $OfsCStr("Mut&e"), $OfsCStr("Ctrl+M"), RXI_MUTE
  .if [xsi].dMute != FALSE                              ;A check mark in place of the icon
    OCall [xsi].Menus::RadioXMenu.SetKind, xdi, IDC_BTN_MUTE, MENU_TYPE_CHECK
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .else
    OCall [xsi].Menus::RadioXMenu.SetKind, xdi, IDC_BTN_MUTE, MENU_TYPE_NORMAL
    mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .endif
  invoke CheckMenuItem, xdi, IDC_BTN_MUTE, ebx
  OCall [xsi].Menus::RadioXMenu.SetItem, xdi, IDM_TIMER, $OfsCStr("Stop &timer..."), $OfsCStr("Ctrl+T"), RXI_TIMER
  .if [xsi].StopTimer.dKind != STOP_NONE                ;A check mark in place of the icon
    OCall [xsi].Menus::RadioXMenu.SetKind, xdi, IDM_TIMER, MENU_TYPE_CHECK
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .else
    OCall [xsi].Menus::RadioXMenu.SetKind, xdi, IDM_TIMER, MENU_TYPE_NORMAL
    mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .endif
  invoke CheckMenuItem, xdi, IDM_TIMER, ebx
  OCall xsi.SortMenu, xdi
  OCall xsi.LangMenu, xdi
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnMenuChar
; Purpose:    Event procedure for WM_MENUCHAR: Alt and a letter that is not in the menu bar.
; Arguments:  Arg1: Character and kind of the menu.
;             Arg2: Menu HANDLE.
; Return:     eax = TRUE if handled, the result is in DWLP_MSGRESULT.

Method Application.OnMenuChar, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  invoke GetMenu, [xsi].hWnd
  .if xax == lParam                                     ;The menu bar, not an open menu
    mov xax, wParam
    movzx eax, ax
    .if eax >= "a" && eax <= "z"
      sub eax, 32
    .endif
    lea xbx, MenuKeys
    .while DWORD ptr [xbx] != 0
      .if eax == [xbx]
        mov ebx, [xbx + sizeof(DWORD)]
        invoke PostMessage, [xsi].hWnd, WM_COMMAND, xbx, 0
        invoke SetWindowLongPtr, [xsi].hWnd, DWLP_MSGRESULT, MNC_CLOSE shl 16
        mov eax, TRUE
        ExitMethod
      .endif
      add xbx, 2*sizeof(DWORD)
    .endw
  .endif
  xor eax, eax
MethodEnd
