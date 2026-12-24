; ==================================================================================================
; Title:      RadioLanguage.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object: language of the program and the menu Options, Language.
; Notes:      - "Language" in the section Settings of Radio.ini has the selected one: EN, DE, ES, PT, IT,
;               RU or ZH. Without Radio.ini (first start) it is the one of Windows. A Radio.ini without
;               this key belongs to an older version, which was English.
;             - Countries and styles are stored in English everywhere. Only the lists and the filters show
;               them in the selected language.
;             - The translations are in Radio_Lang.rc, the functions in RadioTranslate.inc.
; ==================================================================================================


CStr szKeyLang,   "Language"

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ListAgain
; Purpose:    Translate the column of a list again.
; Arguments:  Arg1: List HANDLE.
;             Arg2: Column.
;             Arg3: Language of the texts.
; Return:     Nothing.
; Note:       The country of the found stations is followed by a comma and the format.

ListAgain proc uses xbx xdi hListView:HWND, dColumn:DWORD, dOld:DWORD
  local Item:LVITEM, cText[MAX_NAME_CHARS]:CHR, cNew[2*MAX_NAME_CHARS]:CHR, dCount:DWORD

  mov dCount, $32($invoke(SendMessage, hListView, LVM_GETITEMCOUNT, 0, 0))
  xor ebx, ebx
  .while ebx < dCount
    m2m Item.iSubItem, dColumn, eax
    lea xax, cText
    mov Item.pszText, xax
    mov Item.cchTextMax, lengthof(cText)
    m2z cText[0]
    invoke SendMessage, hListView, LVM_GETITEMTEXT, xbx, addr Item
    xor edi, edi                                        ;xdi -> rest or NULL
    invoke AppTrAgain, dOld, addr cText, addr cNew, MAX_NAME_CHARS
    .if eax == FALSE
      invoke StrRScan, addr cText, ","
      .if xax != NULL
        m2z CHR ptr [xax]
        lea xdi, [xax + sizeof(CHR)]
        invoke AppTrAgain, dOld, addr cText, addr cNew, MAX_NAME_CHARS
      .endif
    .endif
    .if eax != FALSE
      .if xdi != NULL
        invoke StrCat, addr cNew, $OfsCStr(",")
        invoke StrCat, addr cNew, xdi
      .endif
      invoke SetResultText, hListView, ebx, dColumn, addr cNew
    .endif
    inc ebx
  .endw
  ret
ListAgain endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.FillFilter
; Purpose:    Fill the comboboxes with the countries and the styles. The selection stays.
; Arguments:  None.
; Return:     Nothing.
; Note:       Also the ones without a station: "Find more stations" can look for them.

Method Application.FillFilter, uses xbx xdi xsi
  local cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR, cEntry[MAX_STYLE_CHARS]:CHR
  local hCountry:HWND, hStyle:HWND, dKeep:DWORD

  SetObject xsi
  m2m dKeep, [xsi].dFilling, eax
  mov [xsi].dFilling, TRUE
  mov hCountry, $invoke(GetDlgItem, [xsi].hWnd, IDC_COUNTRY)
  mov hStyle, $invoke(GetDlgItem, [xsi].hWnd, IDC_STYLE)
  OCall xsi.GetFilter, addr cCountry, addr cStyle
  invoke SendMessage, hCountry, CB_RESETCONTENT, 0, 0
  invoke SendMessage, hStyle, CB_RESETCONTENT, 0, 0

  mov xdi, [xsi].pStations
  xor ebx, ebx
  .while ebx < [xsi].dStations
    invoke FillCombo, hCountry, addr [xdi].STATION.cCountry
    invoke FillCombo, hStyle, addr [xdi].STATION.cStyle
    add xdi, sizeof(STATION)
    inc ebx
  .endw
  invoke FillCountries, hCountry
  lea xbx, StyleTable
  .while BYTE ptr [xbx] != 0
    invoke MultiByteToWideChar, 1252, 0, xbx, -1, addr cEntry, MAX_STYLE_CHARS
    invoke FillCombo, hStyle, addr cEntry
    invoke SrSkipStyle, xbx
    mov xbx, xax
  .endw

  invoke FilterAll, hCountry, addr cCountry
  invoke FilterAll, hStyle, addr cStyle
  m2m [xsi].dFilling, dKeep, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  FilterAll
; Purpose:    Add "All" and select an entry.
; Arguments:  Arg1: Combobox HANDLE.
;             Arg2: -> English text of the entry, empty = All.
; Return:     Nothing.

FilterAll proc hCombo:HWND, pText:PSTRING
  invoke AppTrStr, $OfsCStr("All")
  invoke SendMessage, hCombo, CB_INSERTSTRING, 0, xax
  invoke SendMessage, hCombo, CB_SETMINVISIBLE, 20, 0
  invoke SendMessage, hCombo, CB_SETCURSEL, 0, 0
  invoke FilterSelect, hCombo, pText
  ret
FilterAll endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FilterSelect
; Purpose:    Select an entry of a filter. Nothing happens if it does not exist.
; Arguments:  Arg1: Combobox HANDLE.
;             Arg2: -> English text.
; Return:     Nothing.

FilterSelect proc hCombo:HWND, pText:PSTRING
  mov xax, pText
  .if CHR ptr [xax] != 0
    invoke AppTrStr, pText
    invoke SendMessage, hCombo, CB_FINDSTRINGEXACT, -1, xax
    .if eax != CB_ERR
      invoke SendMessage, hCombo, CB_SETCURSEL, xax, 0
    .endif
  .endif
  ret
FilterSelect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  FilterText
; Purpose:    Return the English text of the selected entry of a filter.
; Arguments:  Arg1: Combobox HANDLE.
;             Arg2: -> Buffer. Empty = All.
;             Arg3: Its size in characters.
; Return:     Nothing.
; Note:       The item data is the number of the text, zero = a word of the user that is not translated.

FilterText proc uses xbx hCombo:HWND, pBuffer:PSTRING, dSize:DWORD
  mov xax, pBuffer
  m2z CHR ptr [xax]
  invoke SendMessage, hCombo, CB_GETCURSEL, 0, 0
  .if SDWORD ptr eax > 0                                ;0 = All
    mov ebx, eax
    invoke SendMessage, hCombo, CB_GETITEMDATA, xbx, 0
    .if eax != 0 && eax < dTrCount
      invoke AppTrGet, 0, eax
      mov ebx, dSize
      dec ebx
      invoke StrCCopy, pBuffer, xax, ebx
    .else
      invoke GetWindowText, hCombo, pBuffer, dSize
    .endif
  .endif
  ret
FilterText endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.LangInit
; Purpose:    Select the language at the start and translate the main window. Call it before FirstStart.
; Arguments:  None.
; Return:     Nothing.

Method Application.LangInit, uses xbx xdi xsi
  local cKey[16]:CHR

  SetObject xsi
  xor ebx, ebx                                          ;English
  invoke GetFileAttributes, addr [xsi].cIniFile
  .if eax != INVALID_FILE_ATTRIBUTES
    invoke GetPrivateProfileString, offset szSettings, offset szKeyLang, $OfsCStr(""), addr cKey, \
                                    lengthof(cKey), addr [xsi].cIniFile
    .while ebx < LANG_COUNT
      lea xcx, TrCodes
      mov xcx, [xcx + sizeof(POINTER)*xbx]
      invoke StrIComp, xcx, addr cKey
      .break .if eax == 0
      inc ebx
    .endw
  .else
    invoke GetLastError
    .if eax == ERROR_FILE_NOT_FOUND
      invoke GetUserDefaultUILanguage
      and eax, 3FFh                                     ;Without the country
      .while ebx < LANG_COUNT
        lea xcx, TrPrimary
        .break .if eax == [xcx + sizeof(DWORD)*xbx]
        inc ebx
      .endw
      mov [xsi].dLangNew, TRUE
    .endif
  .endif
  .if ebx >= LANG_COUNT
    xor ebx, ebx
  .endif
  invoke AppTrLang, ebx
  invoke AppTrWindow, [xsi].hWnd, 0
  OCall xsi.LangCue
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LangCue
; Purpose:    Set the hint in the empty field for the station name.
; Arguments:  None.
; Return:     Nothing.

Method Application.LangCue, uses xsi
  SetObject xsi
  invoke AppTrStr, $OfsCStr("Text, or with * and ?")
  invoke SendDlgItemMessage, [xsi].hWnd, IDC_NAME, EM_SETCUEBANNER, TRUE, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LangMenu
; Purpose:    Set names and mark of the menu "Language" when it opens. Other menus ignore it.
; Arguments:  Arg1: Popup menu HANDLE.
; Return:     Nothing.

Method Application.LangMenu, uses xbx xsi, hPopup:HMENU
  local cName[32]:CHR, dCommand:DWORD, dText:DWORD

  SetObject xsi
  xor ebx, ebx
  .while ebx < LANG_COUNT
    lea eax, [ebx + IDM_LANG_EN]
    mov dCommand, eax
    imul eax, ebx, TR_STEP
    add eax, TR_FIRST
    mov dText, eax
    invoke LoadString, hInstance, dText, addr cName, lengthof(cName)
    OCall [xsi].Menus::RadioXMenu.SetItem, hPopup, dCommand, addr cName, NULL, 0
    mov ecx, MF_BYCOMMAND or MF_UNCHECKED
    .if ebx == dTrLang
      mov ecx, MF_BYCOMMAND or MF_CHECKED
    .endif
    mov eax, ecx
    invoke CheckMenuItem, hPopup, dCommand, eax
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LangSave
; Purpose:    Write the language to cIniFile.
; Arguments:  None.
; Return:     Nothing.

Method Application.LangSave, uses xsi
  SetObject xsi
  mov eax, dTrLang
  lea xcx, TrCodes
  m2m pTrFormat, [xcx + sizeof(POINTER)*xax], xdx
  invoke WritePrivateProfileString, offset szSettings, offset szKeyLang, pTrFormat, addr [xsi].cIniFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LangLists
; Purpose:    Set the column titles and translate the found and new stations again.
; Arguments:  Arg1: Previous language.
; Return:     Nothing.

Method Application.LangLists, uses xbx xdi xsi, dOld:DWORD
  local LvCol:LVCOLUMN, dKind:DWORD, dCols:DWORD

  SetObject xsi
  lea xdi, [xsi].Lists
  m2z dKind
  .while dKind < LIST_COUNT
    mov eax, dKind
    lea xcx, ListCols
    m2m dCols, [xcx + sizeof(DWORD)*xax], edx
    xor ebx, ebx
    .while ebx < dCols
      imul eax, dKind, LIST_COLS
      add eax, ebx
      lea xcx, ListTitles
      mov xcx, [xcx + sizeof(POINTER)*xax]
      invoke AppTrStr, xcx
      mov LvCol.pszText, xax
      mov LvCol.mask_, LVCF_TEXT
      invoke SendMessage, [xdi].LIST_VIEW.hList, LVM_SETCOLUMN, xbx, addr LvCol
      .if dKind != LV_STATIONS && ebx != 0
        .if dKind != LV_FOUND || ebx == 1               ;Not the addresses
          invoke ListAgain, [xdi].LIST_VIEW.hList, ebx, dOld
        .endif
      .endif
      inc ebx
    .endw
    .if [xdi].LIST_VIEW.sdSort > 0                      ;Other words, other order
      OCall xsi.SortSet, xdi, [xdi].LIST_VIEW.sdSort, [xdi].LIST_VIEW.dDown
    .endif
    add xdi, sizeof(LIST_VIEW)
    inc dKind
  .endw
  invoke InvalidateRect, [xsi].hList, NULL, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutLabels
; Purpose:    Give the label of the volume the room for its text. The slider gets shorter.
; Arguments:  None.
; Return:     Nothing.
; Note:       It changes the basic positions, Layout or LayoutAgain must follow.

Method Application.LayoutLabels, uses xbx xdi xsi
  SetObject xsi
  lea xdi, [xsi].Bases
  assume xdi:ptr CTL_BASE
  .if [xsi].VolBase.right == 0                          ;The values of the dialog template
    xor ebx, ebx
    .while ebx < [xsi].dBases
      .if [xdi].dID == IDC_LBL_VOLUME
        m2m [xsi].VolBase.left, [xdi].Rct.right, eax
        m2m [xsi].hVolLabel, [xdi].hCtl, xax
      .elseif [xdi].dID == IDC_BTN_MUTE
        m2m [xsi].VolBase.top, [xdi].Rct.left, eax
      .elseif [xdi].dID == IDC_VOLUME
        m2m [xsi].VolBase.right, [xdi].Rct.right, eax
        m2m [xsi].VolBase.bottom, [xdi].Rct.left, eax
      .endif
      add xdi, sizeof(CTL_BASE)
      inc ebx
    .endw
  .endif

  invoke TrWidth, [xsi].hVolLabel
  invoke MulDiv, eax, [xsi].dBaseDpi, [xsi].dDpi
  sub eax, [xsi].VolBase.left
  .if SDWORD ptr eax < 0
    xor eax, eax
  .endif
  mov edx, eax                                          ;edx = additional width
  lea xdi, [xsi].Bases
  xor ebx, ebx
  .while ebx < [xsi].dBases
    .if [xdi].dID == IDC_LBL_VOLUME
      mov eax, [xsi].VolBase.left
      add eax, edx
      mov [xdi].Rct.right, eax
    .elseif [xdi].dID == IDC_BTN_MUTE
      mov eax, [xsi].VolBase.top
      add eax, edx
      mov [xdi].Rct.left, eax
    .elseif [xdi].dID == IDC_VOLUME
      mov eax, [xsi].VolBase.bottom
      add eax, edx
      mov [xdi].Rct.left, eax
      mov eax, [xsi].VolBase.right
      sub eax, edx
      mov [xdi].Rct.right, eax
    .endif
    add xdi, sizeof(CTL_BASE)
    inc ebx
  .endw
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutAgain
; Purpose:    Move the controls after a change of their basic positions. The window stays as it is.
; Arguments:  None.
; Return:     Nothing.

Method Application.LayoutAgain, uses xbx xdi xsi
  local Rct:RECT

  SetObject xsi
  OCall xsi.LayoutLabels
  lea xdi, [xsi].Bases
  xor ebx, ebx
  .while ebx < [xsi].dBases
    OCall xsi.LayoutControl, xdi
    add xdi, sizeof(CTL_BASE)
    inc ebx
  .endw
  OCall xsi.AlignVolume
  OCall xsi.LayoutMeasure
  invoke GetClientRect, [xsi].hWnd, addr Rct
  mov ebx, SIZE_RESTORED
  invoke IsZoomed, [xsi].hWnd
  .if eax != FALSE
    mov ebx, SIZE_MAXIMIZED
  .endif
  OCall xsi.LayoutMove, ebx, Rct.right, Rct.bottom
  invoke RedrawWindow, [xsi].hWnd, NULL, 0, RDW_INVALIDATE or RDW_ERASE or RDW_FRAME or RDW_ALLCHILDREN
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SetLanguage
; Purpose:    Change the language while the program is running. The music goes on.
; Arguments:  Arg1: Language, index in TrCodes.
; Return:     Nothing.

Method Application.SetLanguage, uses xbx xdi xsi, dLang:DWORD
  local dOld:DWORD, cNew[2*MAX_NAME_CHARS]:CHR, hFocus:HWND, EqRct:RECT, OutRct:RECT, HistRct:RECT
  local dEqOpen:DWORD, dOutOpen:DWORD, dHistOpen:DWORD, dOutRow:DWORD, dHistRow:DWORD

  SetObject xsi
  m2m dOld, dTrLang, eax
  .if eax == dLang
    ExitMethod
  .endif
  invoke AppTrLang, dLang
  .if eax == FALSE
    ExitMethod
  .endif
  mov hFocus, $invoke(GetFocus)

  ;These windows are opened again below, at the same place
  m2z dEqOpen
  m2z dOutOpen
  m2z dHistOpen
  .if [xsi].Equalizer.hWnd != 0
    inc dEqOpen
    invoke GetWindowRect, [xsi].Equalizer.hWnd, addr EqRct
    OCall [xsi].Equalizer::RadioEqualizer.DestroyDialog, 0
  .endif
  .if [xsi].OutputDlg.hWnd != 0
    inc dOutOpen
    mov dOutRow, $32($invoke(SendMessage, [xsi].OutputDlg.hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
    invoke GetWindowRect, [xsi].OutputDlg.hWnd, addr OutRct
    OCall [xsi].OutputDlg::RadioOutputDlg.DestroyDialog, 0
  .endif
  .if [xsi].History.hWnd != 0
    inc dHistOpen
    mov dHistRow, $32($invoke(SendMessage, [xsi].History.hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
    invoke GetWindowRect, [xsi].History.hWnd, addr HistRct
    OCall [xsi].History::RadioHistory.DestroyDialog, 0
  .endif

  ;Labels, buttons, number of stations, results
  invoke AppTrWindow, [xsi].hWnd, dOld
  invoke AppTrStr, $OfsCStr("Stations")                  ;In Chinese the same word as "Station"
  invoke SetDlgItemText, [xsi].hWnd, IDC_STATIONS, xax
  OCall xsi.LangCue
  OCall xsi.SetVolumeText
  OCall xsi.FillFilter
  OCall xsi.LangLists, dOld

  ;Display. What is playing is shown again by the timer or by CastStatus
  invoke AppTrAgain, dOld, addr [xsi].Display.cStatus, addr cNew, lengthof(cNew)
  .if eax != FALSE
    OCall [xsi].Display::RadioDisplay.SetStatus, addr cNew
  .endif
  invoke AppTrAgain, dOld, addr [xsi].Display.cNote, addr cNew, lengthof(cNew)
  .if eax != FALSE
    OCall [xsi].Display::RadioDisplay.SetNote, addr cNew
  .endif
  .if [xsi].Cast.dSelected != FALSE
    OCall xsi.CastStatus
  .endif
  OCall xsi.TimerTick
  OCall [xsi].Display::RadioDisplay.Update

  OCall [xsi].Menus::RadioXMenu.SetBar
  OCall xsi.LayoutAgain

  .if dEqOpen != FALSE
    OCall [xsi].Equalizer::RadioEqualizer.Open
    invoke MoveWindowVisible, [xsi].Equalizer.hWnd, EqRct.left, EqRct.top
  .endif
  .if dOutOpen != FALSE
    OCall [xsi].OutputDlg::RadioOutputDlg.Open
    invoke MoveWindowVisible, [xsi].OutputDlg.hWnd, OutRct.left, OutRct.top
    .if dOutRow != -1
      invoke SelectItem, [xsi].OutputDlg.hList, dOutRow
    .endif
  .endif
  .if dHistOpen != FALSE
    OCall [xsi].History::RadioHistory.Open
    invoke MoveWindowVisible, [xsi].History.hWnd, HistRct.left, HistRct.top
    .if dHistRow != -1
      invoke SelectItem, [xsi].History.hList, dHistRow
    .endif
  .endif
  .if hFocus != 0
    invoke IsWindow, hFocus                             ;It may have been in one of these windows
    .if eax != FALSE
      invoke SetFocus, hFocus
    .endif
  .endif

  invoke GetFileAttributes, addr [xsi].cIniFile
  .if eax != INVALID_FILE_ATTRIBUTES
    OCall xsi.LangSave
  .endif
MethodEnd
