; ==================================================================================================
; Title:      Radio_More.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object, second part: find, play and add new stations, remove a station,
;             about dialog.
; Notes:      - The new stations are shown in place of the station list. The FOUND_STATIONs belong to
;               the ListView hResults (lParam) until MoreBack releases them.
;             - The search goes on while the user listens to a station.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Method:     Application.AddStation
; Purpose:    Add a station behind the others of its country, in the list and in Radio.ini.
; Arguments:  Arg1: -> FOUND_STATION.
;             Arg2: -> Country name, may be empty.
; Return:     eax = Station index or -1 if failed. Then nothing is changed.

Method Application.AddStation, uses xbx xdi xsi, pStation:PFOUND_STATION, pCountry:PSTRING
  SetObject xsi
  mov ebx, [xsi].dStations
  .if ebx >= MAX_STATIONS || [xsi].pStations == NULL
    mov eax, -1
    ExitMethod
  .endif
  imul edi, ebx, sizeof(STATION)
  add xdi, [xsi].pStations
  assume xdi:PSTATION
  mov [xdi].dSearched, FALSE
  mov xbx, pStation
  invoke StrCCopy, addr [xdi].cName, addr [xbx].FOUND_STATION.cName, MAX_NAME_CHARS - 1
  lea xax, [xdi].cName                                  ;"|" separates the fields of Radio.ini
  .while CHR ptr [xax] != 0
    .if CHR ptr [xax] == "|"
      mov CHR ptr [xax], "/"
    .elseif CHR ptr [xax] < " "
      mov CHR ptr [xax], " "
    .endif
    add xax, sizeof(CHR)
  .endw
  invoke StrLRTrim, addr [xdi].cName, addr [xdi].cName
  invoke StrCCopy, addr [xdi].cURL, addr [xbx].FOUND_STATION.cURL, MAX_URL_CHARS - 1
  invoke StrCCopy, addr [xdi].cCountry, pCountry, MAX_COUNTRY_CHARS - 1
  invoke StrCCopy, addr [xdi].cStyle, addr [xbx].FOUND_STATION.cStyle, MAX_STYLE_CHARS - 1
  invoke FdNormalize, addr [xdi].cName, addr [xdi].cKey
  mov ebx, [xsi].dStations
  inc [xsi].dStations
  OCall xsi.WriteEntry, offset szStations, ebx, addr [xdi].cURL
  .if eax != FALSE
    OCall xsi.ReadEntry, offset szStations, ebx, NULL   ;An ANSI file cannot store all names
    .if eax != FALSE
      OCall xsi.MoveToCountry
      ExitMethod
    .endif
    OCall xsi.WriteEntry, offset szStations, ebx, NULL
  .endif
  assume xdi:NOTHING
  dec [xsi].dStations
  mov eax, -1
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CountryPlace
; Purpose:    Find the place of the last station of the list: behind the last one of the same country,
;             otherwise before the first one of a country that comes later.
; Arguments:  Arg1: -> Country name, may be empty.
; Return:     eax = Station index.

Method Application.CountryPlace, uses xbx xdi xsi, pCountry:PSTRING
  local dRank:DWORD, dLast:DWORD

  SetObject xsi
  mov eax, [xsi].dStations
  dec eax
  mov dLast, eax
  mov ebx, eax
  .while ebx != 0                                       ;Same country, from the end
    dec ebx
    imul edi, ebx, sizeof(STATION)
    add xdi, [xsi].pStations
    invoke lstrcmpi, addr [xdi].STATION.cCountry, pCountry
    .if eax == 0
      lea eax, [ebx + 1]
      ExitMethod
    .endif
  .endw

  OCall xsi.CountryRank, pCountry
  mov dRank, eax
  xor ebx, ebx
  mov xdi, [xsi].pStations
  .while ebx < dLast
    OCall xsi.CountryRank, addr [xdi].STATION.cCountry
    .break .if eax > dRank
    .if eax == dRank                                    ;Two other countries: by name
      invoke lstrcmpi, addr [xdi].STATION.cCountry, pCountry
      .break .if SDWORD ptr eax > 0
    .endif
    add xdi, sizeof(STATION)
    inc ebx
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.CountryRank
; Purpose:    Return the position of a country in cOrder.
; Arguments:  Arg1: -> Country name, may be empty.
; Return:     eax = 0, 1, 2... for the first countries, 1000 for all others, 1001 without a country.

Method Application.CountryRank, uses xbx xdi xsi, pCountry:PSTRING
  local cName[MAX_COUNTRY_CHARS]:CHR, dRank:DWORD

  SetObject xsi
  mov xax, pCountry
  .if CHR ptr [xax] == 0
    mov eax, 1001
    ExitMethod
  .endif
  m2z dRank
  lea xbx, [xsi].cOrder
  .while CHR ptr [xbx] != 0
    lea xdi, cName
    xor ecx, ecx
    .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != ","
      .if ecx < MAX_COUNTRY_CHARS - 1
        mov $SubReg(xax, CHR), CHR ptr [xbx]
        mov CHR ptr [xdi], $SubReg(xax, CHR)
        add xdi, sizeof(CHR)
        inc ecx
      .endif
      add xbx, sizeof(CHR)
    .endw
    m2z CHR ptr [xdi]
    .if CHR ptr [xbx] == ","
      add xbx, sizeof(CHR)
    .endif
    invoke StrLRTrim, addr cName, addr cName
    invoke lstrcmpi, addr cName, pCountry
    .if eax == 0
      mov eax, dRank
      ExitMethod
    .endif
    inc dRank
  .endw
  mov eax, 1000
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  MoreCountry
; Purpose:    Return the country name of a new station.
; Arguments:  Arg1: -> SEARCH_JOB.
;             Arg2: -> FOUND_STATION.
;             Arg3: -> Buffer for MAX_COUNTRY_CHARS characters.
; Return:     Nothing.

MoreCountry proc uses xbx pJob:PSEARCH_JOB, pStation:PFOUND_STATION, pBuffer:PSTRING
  mov xbx, pJob
  .if [xbx].SEARCH_JOB.cCountryName != 0                ;As the user writes it
    invoke StrCopy, pBuffer, addr [xbx].SEARCH_JOB.cCountryName
  .else
    mov xbx, pStation
    invoke CountryName, addr [xbx].FOUND_STATION.cCountry, pBuffer
  .endif
  ret
MoreCountry endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ResultItem
; Purpose:    Return the station of a row of the new stations.
; Arguments:  Arg1: ListView HANDLE.
;             Arg2: Row or -1.
; Return:     xax -> FOUND_STATION or NULL.

ResultItem proc hListView:HWND, dRow:DWORD
  local Item:LVITEM

  .if dRow != -1
    m2m Item.iItem, dRow, eax
    m2z Item.iSubItem
    m2z Item.lParam
    mov Item.mask_, LVIF_PARAM
    invoke SendMessage, hListView, LVM_GETITEM, 0, addr Item
    mov xax, Item.lParam
  .else
    xor eax, eax
  .endif
  ret
ResultItem endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SetResultText
; Purpose:    Set the text of a column.
; Arguments:  Arg1: ListView HANDLE.
;             Arg2: Row.
;             Arg3: Column.
;             Arg4: -> Text.
; Return:     Nothing.

SetResultText proc hListView:HWND, dRow:DWORD, dColumn:DWORD, pText:PSTRING
  local Item:LVITEM

  m2m Item.iItem, dRow, eax
  m2m Item.iSubItem, dColumn, eax
  m2m Item.pszText, pText, xax
  mov Item.mask_, LVIF_TEXT
  invoke SendMessage, hListView, LVM_SETITEM, 0, addr Item
  ret
SetResultText endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreAdd
; Purpose:    Add the selected new stations to the list.
; Arguments:  None.
; Return:     Nothing.

Method Application.MoreAdd, uses xbx xdi xsi
  local cCountry[MAX_COUNTRY_CHARS]:CHR, cText[128]:CHR, dAdded:DWORD, dFailed:DWORD

  SetObject xsi
  .if [xsi].dResults == FALSE
    ExitMethod
  .endif
  m2z dAdded
  m2z dFailed
  mov ebx, -1
  .while TRUE
    mov eax, ebx
    if TARGET_BITNESS eq 64
      cdqe
    endif
    invoke SendMessage, [xsi].hResults, LVM_GETNEXTITEM, xax, LVNI_SELECTED
    .break .if eax == -1
    mov ebx, eax
    invoke ResultItem, [xsi].hResults, ebx
    mov xdi, xax
    .continue .if xdi == NULL || [xdi].FOUND_STATION.dAdded != 0
    invoke MoreCountry, [xsi].pSearch, xdi, addr cCountry
    OCall xsi.AddStation, xdi, addr cCountry
    .if eax == -1
      inc dFailed
      .break
    .endif
    mov [xsi].sdSelected, eax                           ;Selected when the list is shown again
    mov [xsi].dUseList, TRUE
    .if xdi == [xsi].pPreview                           ;It is playing: a normal station from now on
      mov [xsi].sdLast, eax
      mov [xsi].dPreview, FALSE
    .endif
    mov [xsi].dUseOther, FALSE
    inc eax
    mov [xdi].FOUND_STATION.dAdded, eax
    inc dAdded
    invoke SetResultText, [xsi].hResults, ebx, 3, $invoke(AppTrStr, $OfsCStr("In my list"))
  .endw
  .if dAdded != 0
    OCall xsi.SortResults                               ;Sorted by the format: it has changed
    OCall xsi.ApplyFilter
    mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Added to my list: %u"))
    invoke wsprintf, addr cText, pTrFormat, dAdded
    invoke SetDlgItemText, [xsi].hWnd, IDC_TXT_RESULTS, addr cText
  .elseif dFailed == 0
    invoke SetDlgItemText, [xsi].hWnd, IDC_TXT_RESULTS, $invoke(AppTrStr, $OfsCStr("Select one or more stations that are not in the list yet."))
  .endif
  .if dFailed != 0
    invoke AppTrBox, [xsi].hWnd, $OfsCStr("The station could not be written to Radio.ini."), \
                       $OfsCStr("Radio"), MB_OK or MB_ICONERROR
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreBack
; Purpose:    End the search, release the new stations and show the list again.
; Arguments:  None.
; Return:     Nothing.

Method Application.MoreBack, uses xbx xsi
  SetObject xsi
  .if [xsi].dResults == FALSE
    ExitMethod
  .endif
  OCall [xsi].Search::RadioSearch.Cancel
  .if [xsi].dSearching == FALSE && [xsi].pSearch != NULL
    invoke SearchFree, [xsi].pSearch
  .endif                                                ;Otherwise OnMoreDone releases it
  m2z [xsi].pSearch
  mov [xsi].dSearching, FALSE
  mov [xsi].dResults, FALSE
  m2z [xsi].pPreview

  invoke SendMessage, [xsi].hResults, LVM_GETITEMCOUNT, 0, 0
  mov ebx, eax
  .while ebx != 0
    dec ebx
    invoke ResultItem, [xsi].hResults, ebx
    .if xax != NULL
      MemFree xax
    .endif
  .endw
  invoke SendMessage, [xsi].hResults, LVM_DELETEALLITEMS, 0, 0

  .if [xsi].dClosing == FALSE                           ;Otherwise the next start needs the file
    OCall xsi.FoundDelete
  .endif

  mov xbx, $invoke(GetFocus)
  invoke ShowView, [xsi].hWnd, RV_LIST
  OCall xsi.MoreButton
  invoke IsWindowVisible, xbx
  .if eax == FALSE                                      ;The focus was in the new stations
    invoke SetFocus, [xsi].hList
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreButton
; Purpose:    Update the button "Find more stations" of the new stations.
; Arguments:  None.
; Return:     Nothing.

Method Application.MoreButton, uses xbx xdi xsi
  SetObject xsi
  xor edi, edi                                          ;edi = TRUE: enabled
  .if [xsi].dResults != FALSE
    lea xbx, $OfsCStr("Find mor&e stations")
    .if [xsi].dSearching != FALSE
      lea xbx, $OfsCStr("Stop s&earch")
      mov edi, [xsi].Search.dActive                     ;FALSE = already stopping
    .else
      mov xax, [xsi].pSearch
      .if xax != NULL && [xax].SEARCH_JOB.Job.dResult != SRR_END
        inc edi
      .endif
    .endif
    invoke AppTrStr, xbx
    invoke SetDlgItemText, [xsi].hWnd, IDC_BTN_MORE, xax
  .endif
  mov xbx, $invoke(GetDlgItem, [xsi].hWnd, IDC_BTN_MORE)
  .if edi == FALSE
    invoke GetFocus
    .if xax == xbx                                      ;A disabled window must not have the focus
      mov xcx, [xsi].hList
      .if [xsi].dResults != FALSE
        mov xcx, [xsi].hResults
      .endif
      invoke SetFocus, xcx
    .endif
  .endif
  invoke EnableWindow, xbx, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreFocused
; Purpose:    Return the current row of the new stations.
; Arguments:  None.
; Return:     xax -> FOUND_STATION or NULL.

Method Application.MoreFocused, uses xsi
  SetObject xsi
  invoke SendMessage, [xsi].hResults, LVM_GETNEXTITEM, -1, LVNI_FOCUSED
  invoke ResultItem, [xsi].hResults, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreInsert
; Purpose:    Add a row to the new stations.
; Arguments:  Arg1: -> SEARCH_JOB.
;             Arg2: -> FOUND_STATION. It belongs to the list from now on. dOrder must be set.
; Return:     eax = Row or -1 if failed. Then the station is released.

Method Application.MoreInsert, uses xdi xsi, pJob:POINTER, pStation:PFOUND_STATION
  local Item:LVITEM, dRow:DWORD, cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xdi, pStation
  mov dRow, $32($invoke(SendMessage, [xsi].hResults, LVM_GETITEMCOUNT, 0, 0))
  mov Item.mask_, LVIF_TEXT or LVIF_PARAM
  mov Item.iItem, eax
  m2z Item.iSubItem
  mov Item.lParam, xdi
  lea xax, [xdi].FOUND_STATION.cName
  mov Item.pszText, xax
  invoke SendMessage, [xsi].hResults, LVM_INSERTITEM, 0, addr Item
  .if eax == -1
    MemFree xdi
    mov eax, -1
    ExitMethod
  .endif
  invoke MoreCountry, pJob, xdi, addr cText
  invoke AppTrStr, addr cText
  invoke SetResultText, [xsi].hResults, dRow, 1, xax
  invoke AppTrStr, addr [xdi].FOUND_STATION.cStyle
  invoke SetResultText, [xsi].hResults, dRow, 2, xax
  invoke StrComp, addr [xdi].FOUND_STATION.cCodec, $OfsCStr("UNKNOWN")
  .if eax == 0
    m2z [xdi].FOUND_STATION.cCodec
  .endif
  .if [xdi].FOUND_STATION.cCodec == 0 && ([xdi].FOUND_STATION.dFlags & FSF_HLS)
    invoke StrCopy, addr [xdi].FOUND_STATION.cCodec, $OfsCStr("HLS")
  .endif
  .if [xdi].FOUND_STATION.dAdded != 0
    invoke AppTrCopy, addr cText, $OfsCStr("In my list")
  .elseif [xdi].FOUND_STATION.dBitrate >= 8             ;Less is a wrong entry
    invoke wsprintf, addr cText, $OfsCStr("%s %u"), addr [xdi].FOUND_STATION.cCodec, \
                     [xdi].FOUND_STATION.dBitrate
  .else
    invoke StrCopy, addr cText, addr [xdi].FOUND_STATION.cCodec
  .endif
  invoke SetResultText, [xsi].hResults, dRow, 3, addr cText
  mov eax, dRow
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MorePlay
; Purpose:    Play the current new station. It is not added, but remembered as the last one.
; Arguments:  None.
; Return:     Nothing.

Method Application.MorePlay, uses xbx xsi
  SetObject xsi
  OCall xsi.MoreFocused
  .if xax != NULL
    mov xbx, xax
    mov [xsi].pPreview, xbx
    mov [xsi].dPreview, TRUE
    mov [xsi].dUseList, TRUE
    mov [xsi].dUseOther, TRUE
    invoke StrCCopy, addr [xsi].cOtherName, addr [xbx].FOUND_STATION.cName, MAX_NAME_CHARS - 1
    invoke StrCCopy, addr [xsi].cOtherURL, addr [xbx].FOUND_STATION.cURL, MAX_URL_CHARS - 1
    .if [xbx].FOUND_STATION.dAdded != 0                 ;It is in the list already
      mov eax, [xbx].FOUND_STATION.dAdded
      dec eax
      mov [xsi].sdLast, eax
      mov [xsi].sdSelected, eax
      mov [xsi].dPreview, FALSE
      mov [xsi].dUseOther, FALSE
    .endif
    OCall xsi.PlayStart, addr [xbx].FOUND_STATION.cName, addr [xbx].FOUND_STATION.cURL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreStart
; Purpose:    Button "Find more stations": search, search further or stop.
; Arguments:  None.
; Return:     Nothing.

Method Application.MoreStart, uses xbx xdi xsi
  local cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR, cName[MAX_NAME_CHARS]:CHR

  SetObject xsi
  .if [xsi].dSearching != FALSE
    OCall [xsi].Search::RadioSearch.Cancel              ;OnMoreDone follows
    OCall xsi.MoreButton
    ExitMethod
  .endif
  .if [xsi].dResults == FALSE
    OCall xsi.GetFilter, addr cCountry, addr cStyle
    .if cCountry[0] == 0 && cStyle[0] == 0
      ExitMethod
    .endif
    OCall xsi.FindCancel                                ;The lookup would need the same place
    invoke GetDlgItemText, [xsi].hWnd, IDC_NAME, addr cName, lengthof(cName)
    invoke StrLRTrim, addr cName, addr cName
    OCall [xsi].Search::RadioSearch.New, addr cCountry, addr cStyle, addr cName, [xsi].Player.dHls
    .if xax == NULL
      ExitMethod
    .endif
    mov [xsi].pSearch, xax
    OCall xsi.SortSet, addr [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)], -1, FALSE
    mov xdi, [xsi].pStations
    xor ebx, ebx
    .while ebx < [xsi].dStations
      invoke SrKnow, [xsi].pSearch, addr [xdi].STATION.cName, addr [xdi].STATION.cCountry, \
                     addr [xdi].STATION.cURL
      add xdi, sizeof(STATION)
      inc ebx
    .endw
    mov [xsi].dResults, TRUE
    invoke ShowView, [xsi].hWnd, RV_RESULTS
  .endif
  m2z [xsi].dMoreTests
  OCall [xsi].Search::RadioSearch.Begin, [xsi].pSearch
  mov [xsi].dSearching, eax
  mov [xsi].Search.dActive, eax
  OCall xsi.MoreButton
  OCall xsi.MoreStatus
  invoke SetFocus, [xsi].hResults
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoreStatus
; Purpose:    Show the progress or the result of the search.
; Arguments:  None.
; Return:     Nothing.

Method Application.MoreStatus, uses xbx xdi xsi
  local cText[512]:CHR

  SetObject xsi
  mov xdi, [xsi].pSearch
  .if xdi == NULL
    ExitMethod
  .endif
  mov ebx, $32($invoke(SendMessage, [xsi].hResults, LVM_GETITEMCOUNT, 0, 0))
  .if [xsi].dSearching != FALSE
    .if [xsi].Search.dActive == FALSE
      invoke AppTrCopy, addr cText, $OfsCStr("Stopping the search...")
    .else
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Searching... %u tested, %u new stations found."))
      invoke wsprintf, addr cText, pTrFormat, \
                       [xsi].dMoreTests, ebx
    .endif
  .else
    mov eax, [xdi].SEARCH_JOB.Job.dResult
    .if eax == SRR_NOSERVER
      invoke AppTrCopy, addr cText, $OfsCStr("The station directory is not reachable. Try again later.")
    .elseif eax == SRR_END && ebx == 0
      invoke AppTrCopy, addr cText, $OfsCStr("No new station found.")
    .elseif eax == SRR_END
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%u new stations. The directory has no others."))
      invoke wsprintf, addr cText, pTrFormat, ebx
    .elseif eax == SRR_CANCEL
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("Search stopped, %u new stations."))
      invoke wsprintf, addr cText, pTrFormat, ebx
    .else
      mov pTrFormat, $invoke(AppTrStr, $OfsCStr("%u new stations. There may be more."))
      invoke wsprintf, addr cText, pTrFormat, ebx
    .endif
  .endif
  .if ebx != 0
    invoke StrCat, addr cText, $invoke(AppTrStr, $OfsCStr(" Enter or a double click plays one. Nothing is saved until you add it."))
  .endif
  invoke SetDlgItemText, [xsi].hWnd, IDC_TXT_RESULTS, addr cText
MethodEnd

; --------------------------------------------------------------------------------------------------
; Methods:    Application.OnMoreFound, OnMoreDone, OnMoreTest
; Purpose:    Event procedures for the messages of RadioSearch.
; Arguments:  Arg1: -> SEARCH_JOB, 0 or request number.
;             Arg2: -> FOUND_STATION, -> SEARCH_JOB or test number.
; Return:     eax = FALSE.

Method Application.OnMoreFound, uses xbx xdi xsi, wParam:WPARAM, lParam:LPARAM
  local dRow:DWORD

  SetObject xsi
  mov xdi, lParam
  mov xax, wParam
  .if xax != [xsi].pSearch                              ;The view was closed meanwhile
    MemFree xdi
    xor eax, eax
    ExitMethod
  .endif
  mov [xdi].FOUND_STATION.dOrder, $32($invoke(SendMessage, [xsi].hResults, LVM_GETITEMCOUNT, 0, 0))
  OCall xsi.MoreInsert, wParam, xdi
  mov dRow, eax
  .if eax == -1
    xor eax, eax
    ExitMethod
  .endif
  .if dRow == 0
    invoke SelectItem, [xsi].hResults, 0
  .endif
  invoke ColumnsLayout, addr [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)], 0  ;There may be a scroll bar now
  OCall xsi.SortResults
  OCall xsi.MoreStatus
  xor eax, eax
MethodEnd

Method Application.OnMoreDone, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov xax, lParam
  .if xax == [xsi].pSearch
    mov [xsi].dSearching, FALSE
    mov [xsi].Search.dActive, FALSE
    OCall xsi.MoreStatus
    OCall xsi.MoreButton
  .else
    invoke SearchFree, xax
  .endif
  xor eax, eax
MethodEnd

Method Application.OnMoreTest, uses xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  mov eax, DWORD ptr wParam
  mov ecx, DWORD ptr lParam
  .if eax == [xsi].Search.dRequest && [xsi].dSearching != FALSE && ecx > [xsi].dMoreTests
    mov [xsi].dMoreTests, ecx                           ;The testers may post in any order
    OCall xsi.MoreStatus
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.MoveToCountry
; Purpose:    Move the last station to the others of its country. All station numbers behind it change,
;             in the list, in Radio.ini and in the variables.
; Arguments:  None.
; Return:     eax = New station index. If Radio.ini cannot be written, the station stays at the end.

Method Application.MoveToCountry, uses xbx xdi xsi
  local pCopy:POINTER, dLast:DWORD

  SetObject xsi
  mov eax, [xsi].dStations
  dec eax
  mov dLast, eax
  imul edi, eax, sizeof(STATION)
  add xdi, [xsi].pStations                              ;xdi -> last station
  OCall xsi.CountryPlace, addr [xdi].STATION.cCountry
  mov ebx, eax                                          ;ebx = new index
  .if eax == dLast
    ExitMethod
  .endif
  MemAlloc sizeof(STATION)
  mov pCopy, xax
  .if xax == NULL
    mov eax, dLast
    ExitMethod
  .endif
  .if [xsi].Finder.dActive != FALSE
    OCall xsi.FindCancel                                ;A lookup knows the station by its number
  .endif

  ;Radio.ini
  OCall xsi.Renumber, offset szStations, ebx, TRUE
  .if eax == FALSE
    MemFree pCopy
    mov eax, dLast
    ExitMethod
  .endif
  OCall xsi.Renumber, offset szOldAddr, ebx, TRUE
  OCall xsi.Renumber, offset szNoSearch, ebx, TRUE

  ;List
  invoke MemClone, pCopy, xdi, sizeof(STATION)
  mov ecx, dLast
  sub ecx, ebx
  imul eax, ecx, sizeof(STATION)
  imul edi, ebx, sizeof(STATION)
  add xdi, [xsi].pStations                              ;xdi -> new place
  lea xcx, [xdi + sizeof(STATION)]
  mov xdx, xdi
  invoke MemShift, xcx, xdx, eax
  invoke MemClone, xdi, pCopy, sizeof(STATION)
  MemFree pCopy

  ;Numbers
  .if [xsi].sdLast != -1 && SDWORD ptr [xsi].sdLast >= ebx
    inc [xsi].sdLast
  .endif
  .if [xsi].sdSelected != -1 && SDWORD ptr [xsi].sdSelected >= ebx
    inc [xsi].sdSelected
  .endif
  .if [xsi].sdNewItem != -1 && SDWORD ptr [xsi].sdNewItem >= ebx
    inc [xsi].sdNewItem
  .endif
  m2z dLast                                             ;New stations that were added before
  .while TRUE
    invoke ResultItem, [xsi].hResults, dLast
    .break .if xax == NULL
    .if [xax].FOUND_STATION.dAdded > ebx                ;Index + 1
      inc [xax].FOUND_STATION.dAdded
    .endif
    inc dLast
  .endw
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.RemoveStation
; Purpose:    Remove the selected station from the list and from Radio.ini. Then the next row is
;             selected, or the previous one if it was the last.
; Arguments:  None.
; Return:     Nothing.

Method Application.RemoveStation, uses xbx xdi xsi
  local cText[2*MAX_NAME_CHARS + 64]:CHR, dRow:DWORD, dNext:DWORD

  SetObject xsi
  OCall xsi.GetSelected
  .if eax == -1
    ExitMethod
  .endif
  mov ebx, eax
  OCall xsi.GetStation, ebx
  mov xdi, xax
  invoke AppTrCopy, addr cText, $OfsCStr("Remove this station from your list?")
  invoke StrCat, addr cText, $OfsCStr(13, 10, 13, 10)
  invoke StrCat, addr cText, addr [xdi].STATION.cName
  invoke AppTrBox, [xsi].hWnd, addr cText, $OfsCStr("Radio"), MB_YESNO or MB_ICONQUESTION or MB_DEFBUTTON2
  .if eax != IDYES
    ExitMethod
  .endif

  mov dRow, $32($invoke(SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
  inc eax
  OCall xsi.RowStation, eax
  .if eax == -1
    mov eax, dRow
    dec eax
    OCall xsi.RowStation, eax
  .endif
  mov dNext, eax

  OCall xsi.FindCancel                                  ;A lookup knows the station by its number
  OCall xsi.Renumber, offset szStations, ebx, FALSE
  .if eax == FALSE
    invoke AppTrBox, [xsi].hWnd, $OfsCStr("Radio.ini could not be written."), $OfsCStr("Radio"), \
                       MB_OK or MB_ICONERROR
    ExitMethod
  .endif
  OCall xsi.Renumber, offset szOldAddr, ebx, FALSE
  OCall xsi.Renumber, offset szNoSearch, ebx, FALSE

  .if [xsi].sdLast == ebx && [xsi].dPreview == FALSE && [xsi].Player.dState != RPS_STOPPED
    OCall xsi.PlayStop, $OfsCStr("Station removed")
  .endif
  dec [xsi].dStations
  mov ecx, [xsi].dStations
  sub ecx, ebx
  .if ecx != 0
    imul eax, ecx, sizeof(STATION)
    lea xcx, [xdi + sizeof(STATION)]
    mov xdx, xcx
    invoke MemShift, xdi, xdx, eax
  .endif

  ;Station numbers behind it change
  mov eax, [xsi].dStations
  dec eax                                               ;eax = last station or -1
  .if [xsi].sdLast != -1
    .if SDWORD ptr [xsi].sdLast > ebx
      dec [xsi].sdLast
    .elseif [xsi].sdLast == ebx && SDWORD ptr [xsi].sdLast > eax
      mov [xsi].sdLast, eax                             ;Otherwise the next one takes its place
    .endif
  .endif
  .if [xsi].sdNewItem != -1 && SDWORD ptr [xsi].sdNewItem > ebx
    dec [xsi].sdNewItem
  .endif
  mov ecx, dNext
  .if ecx != -1
    .if ecx > ebx
      dec ecx
    .endif
    mov ebx, ecx
  .elseif SDWORD ptr ebx > eax                          ;No other row
    mov ebx, eax
  .endif
  mov [xsi].sdSelected, ebx
  OCall xsi.ApplyFilter
  invoke SetFocus, [xsi].hList
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Renumber
; Purpose:    Change the numbers in a section of Radio.ini after a station was removed or moved. The
;             section is written at once: fast, and never half done.
; Arguments:  Arg1: -> Section name.
;             Arg2: Item.
;             Arg3: TRUE = the last station moves to this item, FALSE = this item is removed.
; Return:     eax = TRUE if succeeded.

Method Application.Renumber, uses xbx xdi xsi, pSection:PSTRING, dItem:DWORD, dInsert:DWORD
  local pText:PSTRING, pNew:PSTRING, pLast:PSTRING, pRest:PSTRING, dNumber:DWORD, dDone:DWORD

  SetObject xsi
  mov pText, $invoke(LoadSection, addr [xsi].cIniFile, pSection)
  .if xax == NULL
    ExitMethod
  .endif

  ;Size and the entry of the last station
  m2z pLast
  mov ebx, MAX_ENTRY_CHARS
  mov xdi, pText
  .while CHR ptr [xdi] != 0
    invoke EntryNumber, xdi, addr pRest
    .if eax == [xsi].dStations
      m2m pLast, pRest, xcx
    .endif
    invoke StrLength, xdi
    lea ebx, [ebx + eax + 4]                            ;The number can get longer
    lea xdi, [xdi + sizeof(CHR)*xax + sizeof(CHR)]
  .endw
  mov xax, pText
  .if CHR ptr [xax] == 0                                ;Nothing to do
    MemFree pText
    mov eax, TRUE
    ExitMethod
  .endif
  imul ebx, ebx, sizeof(CHR)
  MemAlloc xbx
  mov pNew, xax
  .if xax == NULL
    MemFree pText
    xor eax, eax
    ExitMethod
  .endif

  mov xbx, xax                                          ;xbx -> new text
  mov xdi, pText
  inc dItem                                             ;Now a number
  mov dDone, FALSE
  .while CHR ptr [xdi] != 0
    mov dNumber, $32($invoke(EntryNumber, xdi, addr pRest))
    .if eax != 0 && dInsert != FALSE
      .if eax == [xsi].dStations && pLast != NULL
        jmp @@Next                                      ;Written at its new place
      .endif
      .if eax >= dItem
        .if dDone == FALSE && pLast != NULL
          mov dDone, TRUE
          invoke wsprintf, xbx, $OfsCStr("%u"), dItem
          lea xbx, [xbx + sizeof(CHR)*xax]
          invoke StrCopy, xbx, pLast
          invoke StrLength, xbx
          lea xbx, [xbx + sizeof(CHR)*xax + sizeof(CHR)]
        .endif
        inc dNumber
      .endif
    .elseif eax != 0
      .if eax == dItem
        jmp @@Next
      .endif
      .if eax > dItem
        dec dNumber
      .endif
    .endif
    .if dNumber != 0
      invoke wsprintf, xbx, $OfsCStr("%u"), dNumber     ;The text can be too long for wsprintf
      lea xbx, [xbx + sizeof(CHR)*xax]
      invoke StrCopy, xbx, pRest
    .else
      invoke StrCopy, xbx, xdi                          ;Not a station
    .endif
    invoke StrLength, xbx
    lea xbx, [xbx + sizeof(CHR)*xax + sizeof(CHR)]
@@Next:
    invoke StrLength, xdi
    lea xdi, [xdi + sizeof(CHR)*xax + sizeof(CHR)]
  .endw
  m2z CHR ptr [xbx]
  mov xax, pNew
  .if xax == xbx                                        ;Empty: two zeros
    m2z CHR ptr [xbx + sizeof(CHR)]
  .endif
  OCall xsi.IniReady
  .if eax != FALSE
    invoke WritePrivateProfileSection, pSection, pNew, addr [xsi].cIniFile
  .endif
  mov ebx, eax
  MemFree pNew
  MemFree pText
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ShowAbout
; Purpose:    Show the about dialog.
; Arguments:  None.
; Return:     Nothing.

Method Application.ShowAbout, uses xsi
  local Dlg:$Obj(RadioAbout)

  SetObject xsi
  .if [xsi].pModal == NULL
    New Dlg::RadioAbout
    OCall Dlg::RadioAbout.Init, xsi, [xsi].hWnd
    m2m Dlg.dHlsPlugin, [xsi].Player.dHls, eax
    lea xax, Dlg
    mov [xsi].pModal, xax
    OCall Dlg::RadioAbout.Show
    m2z [xsi].pModal
    OCall Dlg::RadioAbout.Done
  .endif
MethodEnd
