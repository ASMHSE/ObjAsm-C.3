; ==================================================================================================
; Title:      RadioSort.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object, sixth part: columns and sorting of the three lists.
; Notes:      - The lists are ListViews in report mode with their own header. A click on a column sorts
;               it ascending, the second one descending and the third one returns to the own order.
;             - Sorting changes only pRows (station list) or the order of the rows (other lists). The
;               station numbers and Radio.ini stay as they are.
;             - Texts are compared as Windows does it for the language of the user: accents do not
;               separate the letters, numbers count by value ("Radio 2" comes before "Radio 105").
;             - The columns always fill the list. If the user changes one, the columns at its right
;               give or take the space. LIST_VIEW.dWidths has the widths in 1/10000 of the list, so
;               they do not depend on the DPI.
; ==================================================================================================


COL_WHOLE         equ   10000                           ;Width of the list in LIST_VIEW.dWidths
COL_MIN           equ   40                              ;Smallest column, pixels at 96 DPI
COL_MIN_PART      equ   500                             ;Smallest column in Radio.ini
SORT_FLAGS        equ   LINGUISTIC_IGNORECASE or SORT_DIGITSASNUMBERS

;Column titles. They are translated when they are shown, Radio.ini has the English ones
CStr szColStation,  "Station"
CStr szColCountry,  "Country"
CStr szColStyle,    "Style"
CStr szColAddress,  "Address"
CStr szColFormat,   "Format"
CStr szColOrigin,   "Country, format"
;Texts of the menu "Sort by"
CStr szSortMine,    "&My order"
CStr szSortFound,   "&Order found"
CStr szSortStation, "&Station"
CStr szSortCountry, "&Country"
CStr szSortStyle,   "St&yle"
CStr szSortAddress, "&Address"
CStr szSortFormat,  "&Format"
;Keys of Radio.ini
CStr szKeySort,     "SortBy"                            ;Title of a column of the station list
CStr szKeyDown,     "SortDown"
CStr szKeyCols,     "Columns"
CStr szKeyColsF,    "ColumnsAddresses"
CStr szKeyColsR,    "ColumnsNewStations"

.const
;In the order of the lists: LV_STATIONS, LV_FOUND, LV_RESULTS
ListIDs           dd    IDC_STATIONS, IDC_FOUND, IDC_RESULTS
ListCols          dd    LIST_COLS, 3, LIST_COLS
ListWidths        dd    3600, 2400, 2000, 2000
                  dd    3333, 3333, 3334, 0
                  dd    4200, 2200, 1800, 1800
align @WordSize
ListTitles        POINTER szColStation, szColCountry, szColStyle, szColAddress
                  POINTER szColStation, szColOrigin, szColAddress, szColAddress
                  POINTER szColStation, szColCountry, szColStyle, szColFormat
ListKeys          POINTER szKeyCols, szKeyColsF, szKeyColsR
SortTexts         POINTER szSortMine, szSortStation, szSortCountry, szSortStyle, szSortAddress
                  POINTER szSortFound, szSortStation, szSortCountry, szSortAddress, szSortFormat
                  POINTER szSortFound, szSortStation, szSortCountry, szSortStyle, szSortFormat

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.CurrentList
; Purpose:    Return the list that is shown.
; Arguments:  None.
; Return:     xax -> LIST_VIEW.

Method Application.CurrentList, uses xsi
  SetObject xsi
  xor eax, eax                                          ;LV_STATIONS
  .if [xsi].pChoice != NULL
    mov eax, LV_FOUND
  .elseif [xsi].dResults != FALSE
    mov eax, LV_RESULTS
  .endif
  imul eax, eax, sizeof(LIST_VIEW)
  lea xax, [xsi + xax].Lists
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  StationText
; Purpose:    Return the text of a column of the station list, as the user sees it.
; Arguments:  Arg1: -> STATION.
;             Arg2: Column.
; Return:     xax -> Text.

StationText proc pStation:POINTER, dColumn:DWORD
  mov xax, pStation
  mov ecx, dColumn
  .if ecx == 0
    lea xax, [xax].STATION.cName
  .elseif ecx == 1
    invoke AppTrStr, addr [xax].STATION.cCountry
  .elseif ecx == 2
    invoke AppTrStr, addr [xax].STATION.cStyle
  .else
    lea xax, [xax].STATION.cURL
  .endif
  ret
StationText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SortCompare
; Purpose:    Compare two rows. Empty texts are always last, equal texts are ordered by the name.
; Arguments:  Arg1: -> Text of the first row.
;             Arg2: -> Station name of the first row.
;             Arg3: -> Text of the second row.
;             Arg4: -> Station name of the second row.
;             Arg5: TRUE = descending. The names are always ascending.
; Return:     eax < 0: first row before the second one, 0 = equal, > 0: behind it.

SortCompare proc uses xbx xdi pText1:PSTRING, pName1:PSTRING, pText2:PSTRING, pName2:PSTRING, dDown:DWORD
  mov xbx, pText1
  mov xdi, pText2
  .if CHR ptr [xbx] == 0 || CHR ptr [xdi] == 0
    movzx eax, CHR ptr [xbx]
    movzx ecx, CHR ptr [xdi]
    .if eax != ecx
      .if eax == 0
        inc eax                                         ;The first one is empty
      .else
        mov eax, -1
      .endif
      ret
    .endif
  .else
    invoke CompareString, LOCALE_USER_DEFAULT, SORT_FLAGS, xbx, -1, xdi, -1
    .if eax != 0 && eax != CSTR_EQUAL                   ;0 = failed
      sub eax, CSTR_EQUAL
      .if dDown != FALSE
        neg eax
      .endif
      ret
    .endif
  .endif
  invoke CompareString, LOCALE_USER_DEFAULT, SORT_FLAGS, pName1, -1, pName2, -1
  .if eax != 0
    sub eax, CSTR_EQUAL
  .endif
  ret
SortCompare endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ItemOrder
; Purpose:    Return the place of a row in the own order of its list.
; Arguments:  Arg1: -> LIST_VIEW of the found or new stations.
;             Arg2: Row.
; Return:     eax = Place.

ItemOrder proc uses xbx pList:POINTER, dRow:DWORD
  mov xbx, pList
  invoke ResultItem, [xbx].LIST_VIEW.hList, dRow        ;lParam. Found stations: the place
  .if [xbx].LIST_VIEW.dKind == LV_RESULTS
    mov eax, [xax].FOUND_STATION.dOrder
  .endif
  ret
ItemOrder endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SortItemProc
; Purpose:    Callback of LVM_SORTITEMSEX: compare two rows of the found or new stations.
; Arguments:  Arg1: First row.
;             Arg2: Second row.
;             Arg3: -> LIST_VIEW.
; Return:     eax < 0, 0 or > 0, see SortCompare.

SortItemProc proc uses xbx xdi lParam1:LPARAM, lParam2:LPARAM, lParamSort:LPARAM
  local Item:LVITEM, dOrder:DWORD, dDown:DWORD
  local cText1[MAX_FOUND_URL]:CHR, cName1[MAX_NAME_CHARS]:CHR
  local cText2[MAX_FOUND_URL]:CHR, cName2[MAX_NAME_CHARS]:CHR

  mov xbx, lParamSort
  .if [xbx].LIST_VIEW.sdSort != -1
    mov xdi, [xbx].LIST_VIEW.hList
    m2m dDown, [xbx].LIST_VIEW.dDown, eax
    m2m Item.iSubItem, [xbx].LIST_VIEW.sdSort, eax
    mov Item.cchTextMax, MAX_FOUND_URL
    lea xax, cText1
    mov Item.pszText, xax
    invoke SendMessage, xdi, LVM_GETITEMTEXT, lParam1, addr Item
    lea xax, cText2
    mov Item.pszText, xax
    invoke SendMessage, xdi, LVM_GETITEMTEXT, lParam2, addr Item
    m2z Item.iSubItem
    mov Item.cchTextMax, MAX_NAME_CHARS
    lea xax, cName1
    mov Item.pszText, xax
    invoke SendMessage, xdi, LVM_GETITEMTEXT, lParam1, addr Item
    lea xax, cName2
    mov Item.pszText, xax
    invoke SendMessage, xdi, LVM_GETITEMTEXT, lParam2, addr Item
    invoke SortCompare, addr cText1, addr cName1, addr cText2, addr cName2, dDown
    .if eax != 0
      ret
    .endif
  .endif
  mov dOrder, $32($invoke(ItemOrder, xbx, DWORD ptr lParam1))
  invoke ItemOrder, xbx, DWORD ptr lParam2
  mov ecx, dOrder
  sub ecx, eax
  mov eax, ecx
  ret
SortItemProc endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ColumnsApply
; Purpose:    Set the widths of all columns. The ones that shrink come first, otherwise a horizontal
;             scroll bar would appear for a moment. The list is drawn once and not for each column.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: -> Widths in pixels.
; Return:     Nothing.

ColumnsApply proc uses xbx xdi xsi pList:POINTER, pWidths:POINTER
  local dGrow:DWORD, dCols:DWORD, dDrawOff:DWORD

  mov xsi, pList
  m2z dDrawOff
  inc [xsi].LIST_VIEW.dBusy                             ;ColumnDrag ignores these changes
  mov eax, [xsi].LIST_VIEW.dKind
  lea xcx, ListCols
  m2m dCols, [xcx + sizeof(DWORD)*xax], edx
  m2z dGrow
  .while dGrow < 2
    xor ebx, ebx
    .while ebx < dCols
      mov xcx, pWidths
      mov edi, [xcx + sizeof(DWORD)*xbx]
      invoke SendMessage, [xsi].LIST_VIEW.hList, LVM_GETCOLUMNWIDTH, xbx, 0
      .if (edi < eax && dGrow == 0) || (edi > eax && dGrow != 0)
        .if dDrawOff == FALSE
          invoke IsWindowVisible, [xsi].LIST_VIEW.hList ;WM_SETREDRAW would show a hidden list
          .if eax != FALSE
            mov dDrawOff, TRUE
            invoke SendMessage, [xsi].LIST_VIEW.hList, WM_SETREDRAW, FALSE, 0
          .endif
        .endif
        invoke SendMessage, [xsi].LIST_VIEW.hList, LVM_SETCOLUMNWIDTH, xbx, xdi
      .endif
      inc ebx
    .endw
    inc dGrow
  .endw
  .if dDrawOff != FALSE
    invoke SendMessage, [xsi].LIST_VIEW.hList, WM_SETREDRAW, TRUE, 0
    invoke InvalidateRect, [xsi].LIST_VIEW.hList, NULL, FALSE
  .endif
  dec [xsi].LIST_VIEW.dBusy
  ret
ColumnsApply endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ColumnsLayout
; Purpose:    Fit the columns to the width of the list.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: Change of the width that comes next, or 0.
; Return:     Nothing.

ColumnsLayout proc uses xbx xdi xsi pList:POINTER, sdChange:SDWORD
  local Rct:RECT, dWidths[LIST_COLS]:DWORD, dLast:DWORD, dWhole:DWORD

  mov xsi, pList
  m2z dWhole
  .while TRUE
    invoke GetClientRect, [xsi].LIST_VIEW.hList, addr Rct  ;Without the scroll bar
    mov edi, Rct.right
    add edi, sdChange
    mov Rct.right, edi
    .break .if SDWORD ptr edi <= 0 || edi == dWhole
    m2m dLast, dWhole, eax
    mov dWhole, edi                                     ;Rct.right = rest
    invoke TouchLast, xsi
    .if eax != 0                                        ;Touch mode: the last column has a fixed width
      invoke TouchColumns, xsi, dWhole, addr dWidths
      invoke ColumnsApply, xsi, addr dWidths
      .break .if dLast != 0 || sdChange != 0
      .continue
    .endif
    mov eax, [xsi].LIST_VIEW.dKind
    lea xcx, ListCols
    mov edi, [xcx + sizeof(DWORD)*xax]
    dec edi                                             ;edi = last column
    xor ebx, ebx
    .while ebx < edi
      mov eax, [xsi + sizeof(DWORD)*xbx].LIST_VIEW.dWidths
      mul dWhole
      add eax, COL_WHOLE/2
      mov ecx, COL_WHOLE
      xor edx, edx
      div ecx
      mov dWidths[sizeof(DWORD)*xbx], eax
      sub Rct.right, eax
      inc ebx
    .endw
    mov eax, Rct.right
    mov dWidths[sizeof(DWORD)*xdi], eax
    invoke ColumnsApply, xsi, addr dWidths
    .break .if dLast != 0 || sdChange != 0
                                                        ;                             ;Twice is enough: a horizontal scroll bar can
  .endw                                                 ;  cause a vertical one
  ret
ColumnsLayout endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ColumnDrag
; Purpose:    The user changes the width of a column: move the limit between this column and the next
;             one. The other columns at the right give space when the next one is at its minimum.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: Column.
;             Arg3: Wanted width.
; Return:     Nothing.

ColumnDrag proc uses xbx xdi xsi pList:POINTER, dColumn:DWORD, sdWidth:SDWORD
  local Rct:RECT, dWidths[LIST_COLS]:DWORD, dMin:DWORD, dLast:DWORD, dSum:DWORD, sdNeed:SDWORD
  local dFixed:DWORD

  mov xsi, pList
  mov eax, [xsi].LIST_VIEW.dKind
  lea xcx, ListCols
  mov eax, [xcx + sizeof(DWORD)*xax]
  dec eax
  mov dLast, eax
  mov dFixed, $32($invoke(TouchLast, xsi))
  .if eax != 0
    dec dLast
    mov dWidths[3*sizeof(DWORD)], eax
  .endif
  mov eax, dLast
  .if dColumn >= eax                                    ;The end of the last column is fixed
    ret
  .endif
  invoke GetClientRect, [xsi].LIST_VIEW.hList, addr Rct
  mov eax, dFixed
  sub Rct.right, eax
  mov ebx, $32($invoke(DpiGetForWindow, [xsi].LIST_VIEW.hList))
  mov dMin, $32($invoke(MulDiv, COL_MIN, ebx, 96))

  mov edi, Rct.right                                    ;edi = space for this and the next columns
  xor ebx, ebx
  .while ebx <= dLast
    invoke SendMessage, [xsi].LIST_VIEW.hList, LVM_GETCOLUMNWIDTH, xbx, 0
    mov dWidths[sizeof(DWORD)*xbx], eax
    .if ebx < dColumn
      sub edi, eax
    .endif
    inc ebx
  .endw
  mov ecx, dLast
  sub ecx, dColumn
  imul ecx, dMin                                        ;Minimum of the next columns
  mov eax, edi
  sub eax, ecx                                          ;eax = maximum of this column
  .if SDWORD ptr eax < dMin
    ret
  .endif
  .if SDWORD ptr eax > sdWidth
    mov eax, sdWidth
  .endif
  .if SDWORD ptr eax < dMin
    mov eax, dMin
  .endif
  mov ebx, dColumn
  mov dWidths[sizeof(DWORD)*xbx], eax
  sub edi, eax                                          ;edi = space for the next columns

  m2z dSum
  .while ebx < dLast
    inc ebx
    mov eax, dWidths[sizeof(DWORD)*xbx]
    add dSum, eax
  .endw
  mov eax, dSum
  sub eax, edi
  mov sdNeed, eax                                       ;> 0: they must give space
  mov ebx, dColumn
  .if SDWORD ptr eax <= 0
    sub dWidths[sizeof(DWORD)*xbx + sizeof(DWORD)], eax
  .else
    .while ebx < dLast && sdNeed > 0
      inc ebx
      mov eax, dWidths[sizeof(DWORD)*xbx]
      sub eax, dMin
      .if SDWORD ptr eax > 0
        .if SDWORD ptr eax > sdNeed
          mov eax, sdNeed
        .endif
        sub dWidths[sizeof(DWORD)*xbx], eax
        sub sdNeed, eax
      .endif
    .endw
  .endif
  invoke ColumnsApply, xsi, addr dWidths

  ;Remember the parts
  mov edi, COL_WHOLE
  xor ebx, ebx
  .while ebx < dLast
    mov eax, dWidths[sizeof(DWORD)*xbx]
    mov ecx, COL_WHOLE
    mul ecx
    mov ecx, Rct.right
    shr ecx, 1
    add eax, ecx
    xor edx, edx
    div Rct.right
    mov [xsi + sizeof(DWORD)*xbx].LIST_VIEW.dWidths, eax
    sub edi, eax
    inc ebx
  .endw
  mov [xsi + sizeof(DWORD)*xbx].LIST_VIEW.dWidths, edi
  ret
ColumnDrag endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ColumnsRead
; Purpose:    Read the widths of the last session. If something is wrong, the default stays.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: -> Text: part,part,...
; Return:     Nothing.

ColumnsRead proc uses xbx xdi xsi pList:POINTER, pText:PSTRING
  local dWidths[LIST_COLS]:DWORD, dSum:DWORD

  mov xsi, pList
  mov eax, [xsi].LIST_VIEW.dKind
  lea xcx, ListCols
  mov edi, [xcx + sizeof(DWORD)*xax]
  .if dTouchDpi != 0
    mov edi, 3
  .endif
  m2z dSum
  xor ebx, ebx
  .while ebx < edi
    lea xax, dWidths[sizeof(DWORD)*xbx]
    invoke PosValue, pText, xax
    .if xax == NULL || dWidths[sizeof(DWORD)*xbx] < COL_MIN_PART || dWidths[sizeof(DWORD)*xbx] > COL_WHOLE
      ret
    .endif
    mov ecx, dWidths[sizeof(DWORD)*xbx]
    add dSum, ecx
    inc ebx
    .if ebx < edi
      .if CHR ptr [xax] != ","
        ret
      .endif
      add xax, sizeof(CHR)
    .elseif CHR ptr [xax] != 0
      ret
    .endif
    mov pText, xax
  .endw
  .if dSum == COL_WHOLE
    xor ebx, ebx
    .while ebx < edi
      mov eax, dWidths[sizeof(DWORD)*xbx]
      mov [xsi + sizeof(DWORD)*xbx].LIST_VIEW.dWidths, eax
      inc ebx
    .endw
  .endif
  ret
ColumnsRead endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SortArrow
; Purpose:    Show the sorted column and the direction in the header.
; Arguments:  Arg1: -> LIST_VIEW.
; Return:     Nothing.

SortArrow proc uses xbx xdi xsi pList:POINTER
  local Item:HDITEM, dCols:DWORD

  mov xsi, pList
  mov xdi, $invoke(SendMessage, [xsi].LIST_VIEW.hList, LVM_GETHEADER, 0, 0)
  mov dCols, $32($invoke(SendMessage, xdi, HDM_GETITEMCOUNT, 0, 0))
  xor ebx, ebx
  .while SDWORD ptr ebx < dCols
    mov Item.mask_, HDI_FORMAT
    invoke SendMessage, xdi, HDM_GETITEM, xbx, addr Item
    and Item.fmt, not (HDF_SORTUP or HDF_SORTDOWN)
    .if ebx == [xsi].LIST_VIEW.sdSort
      .if [xsi].LIST_VIEW.dDown == FALSE
        or Item.fmt, HDF_SORTUP
      .else
        or Item.fmt, HDF_SORTDOWN
      .endif
    .endif
    mov Item.mask_, HDI_FORMAT
    invoke SendMessage, xdi, HDM_SETITEM, xbx, addr Item
    inc ebx
  .endw
  ret
SortArrow endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListsInit
; Purpose:    Create the columns and read the settings. Called by CtlsSet.
; Arguments:  None.
; Return:     Nothing.

Method Application.ListsInit, uses xbx xdi xsi
  local LvCol:LVCOLUMN, dKind:DWORD, dCols:DWORD, cText[64]:CHR

  SetObject xsi
  m2z dKind
  lea xdi, [xsi].Lists
  assume xdi:ptr LIST_VIEW
  .while dKind < LIST_COUNT
    mov eax, dKind
    mov [xdi].dKind, eax
    mov [xdi].sdSort, -1
    lea xcx, ListCols
    m2m dCols, [xcx + sizeof(DWORD)*xax], edx
    lea xcx, ListIDs
    mov ebx, [xcx + sizeof(DWORD)*xax]
    mov [xdi].hList, $invoke(GetDlgItem, [xsi].hWnd, ebx)
    xor ebx, ebx
    .while ebx < LIST_COLS
      imul eax, dKind, LIST_COLS
      add eax, ebx
      lea xcx, ListWidths
      mov ecx, [xcx + sizeof(DWORD)*xax]
      mov [xdi + sizeof(DWORD)*xbx].dWidths, ecx
      .if ebx < dCols
        lea xcx, ListTitles
        mov xcx, [xcx + sizeof(POINTER)*xax]
        invoke AppTrStr, xcx
        mov LvCol.pszText, xax
        mov LvCol.mask_, LVCF_WIDTH or LVCF_TEXT or LVCF_FMT
        mov LvCol.fmt, LVCFMT_LEFT
        mov LvCol.cx_, 40
        invoke SendMessage, [xdi].hList, LVM_INSERTCOLUMN, xbx, addr LvCol
      .endif
      inc ebx
    .endw
    invoke HeaderInit, [xdi].hList
    mov eax, dKind
    lea xcx, ListKeys
    mov xbx, [xcx + sizeof(POINTER)*xax]
    invoke GetPrivateProfileString, offset szSettings, xbx, $OfsCStr(""), addr cText, lengthof(cText), \
                                    addr [xsi].cIniFile
    invoke ColumnsRead, xdi, addr cText
    add xdi, sizeof(LIST_VIEW)
    inc dKind
  .endw

  ;Only the station list remembers its sorting. An unknown name means the own order
  lea xdi, [xsi].Lists
  invoke GetPrivateProfileString, offset szSettings, offset szKeySort, $OfsCStr(""), addr cText, \
                                  lengthof(cText), addr [xsi].cIniFile
  xor ebx, ebx
  .while ebx < LIST_COLS
    lea xcx, ListTitles
    mov xcx, [xcx + sizeof(POINTER)*xbx]
    invoke StrIComp, xcx, addr cText
    .if eax == 0
      mov [xdi].sdSort, ebx
      invoke GetPrivateProfileInt, offset szSettings, offset szKeyDown, 0, addr [xsi].cIniFile
      .if eax == 1
        mov [xdi].dDown, TRUE
      .endif
      .break
    .endif
    inc ebx
  .endw
  invoke SortArrow, xdi
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ListsSave
; Purpose:    Write sorting and column widths to Radio.ini.
; Arguments:  None.
; Return:     Nothing.

Method Application.ListsSave, uses xbx xdi xsi
  local cText[64]:CHR, pKey:PSTRING

  SetObject xsi
  lea xdi, [xsi].Lists
  assume xdi:ptr LIST_VIEW
  lea xbx, $OfsCStr("")
  .if [xdi].sdSort != -1
    mov eax, [xdi].sdSort
    lea xcx, ListTitles
    mov xbx, [xcx + sizeof(POINTER)*xax]
  .endif
  invoke WritePrivateProfileString, offset szSettings, offset szKeySort, xbx, addr [xsi].cIniFile
  OCall xsi.WriteSetting, offset szKeyDown, [xdi].dDown
  xor ebx, ebx
  .while ebx < LIST_COUNT
    .if ebx == LV_FOUND || dTouchDpi != 0
      invoke wsprintf, addr cText, $OfsCStr("%u,%u,%u"), [xdi].dWidths, [xdi].dWidths[4], [xdi].dWidths[8]
    .else
      invoke wsprintf, addr cText, $OfsCStr("%u,%u,%u,%u"), [xdi].dWidths, [xdi].dWidths[4], \
                       [xdi].dWidths[8], [xdi].dWidths[12]
    .endif
    lea xcx, ListKeys
    mov xax, [xcx + sizeof(POINTER)*xbx]
    mov pKey, $invoke(TouchKey, xax)
    invoke WritePrivateProfileString, offset szSettings, pKey, addr cText, addr [xsi].cIniFile
    add xdi, sizeof(LIST_VIEW)
    inc ebx
  .endw
  assume xdi:NOTHING
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.LayoutList
; Purpose:    Adjust the columns of all lists to their width.
; Arguments:  Arg1: Change of the width that comes next, or 0.
; Return:     Nothing.

Method Application.LayoutList, uses xbx xdi xsi, sdChange:SDWORD
  SetObject xsi
  lea xdi, [xsi].Lists
  xor ebx, ebx
  .while ebx < LIST_COUNT
    invoke ColumnsLayout, xdi, sdChange
    add xdi, sizeof(LIST_VIEW)
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnHeader
; Purpose:    Handle a notification of the header of a list or of a click on a column.
; Arguments:  Arg1: -> NMHDR.
; Return:     eax = TRUE if it was handled: Windows must not change the width itself.

Method Application.OnHeader, uses xbx xdi xsi, pNotify:POINTER
  local dKind:DWORD, dWidth:DWORD

  SetObject xsi
  mov xbx, pNotify
  mov eax, [xbx].NMHDR.code
  .if eax != LVN_COLUMNCLICK && eax != HDN_ITEMCHANGING && eax != HDN_ITEMDBLCLICK
    xor eax, eax
    ExitMethod
  .endif
  m2z dKind
  lea xdi, [xsi].Lists
  .while TRUE
    invoke SendMessage, [xdi].LIST_VIEW.hList, LVM_GETHEADER, 0, 0
    .break .if xax == [xbx].NMHDR.hwndFrom
    mov xax, [xdi].LIST_VIEW.hList
    .break .if xax == [xbx].NMHDR.hwndFrom
    add xdi, sizeof(LIST_VIEW)
    inc dKind
    .if dKind == LIST_COUNT                             ;Another control
      xor eax, eax
      ExitMethod
    .endif
  .endw

  .if [xbx].NMHDR.code == LVN_COLUMNCLICK && [xsi].dTouch != FALSE && dKind == LV_STATIONS && \
      [xbx].NMLISTVIEW.iSubItem == 3                    ;Column with the Play buttons
  .elseif [xbx].NMHDR.code == HDN_ITEMDBLCLICK && [xsi].dTouch != FALSE && dKind == LV_STATIONS && \
      [xbx].NMHEADER.iItem == 3
  .elseif [xbx].NMHDR.code == LVN_COLUMNCLICK
    OCall xsi.SortClick, xdi, [xbx].NMLISTVIEW.iSubItem
  .elseif [xbx].NMHDR.code == HDN_ITEMDBLCLICK          ;Second of two fast clicks
    OCall xsi.SortClick, xdi, [xbx].NMHEADER.iItem
  .elseif [xdi].LIST_VIEW.dBusy == 0
    mov xcx, [xbx].NMHEADER.pitem
    .if xcx != NULL && ([xcx].HDITEM.mask_ & HDI_WIDTH)
      m2m dWidth, [xcx].HDITEM.cxy, eax
      invoke ColumnDrag, xdi, [xbx].NMHEADER.iItem, dWidth
      invoke SetWindowLongPtr, [xsi].hWnd, DWLP_MSGRESULT, TRUE
      mov eax, TRUE
      ExitMethod
    .endif
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SortClick
; Purpose:    A click on a column: ascending, descending, own order.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: Column.
; Return:     Nothing.

Method Application.SortClick, uses xsi, pList:POINTER, dColumn:DWORD
  SetObject xsi
  mov xcx, pList
  mov eax, dColumn
  .if eax != [xcx].LIST_VIEW.sdSort
    OCall xsi.SortSet, pList, eax, FALSE
  .elseif [xcx].LIST_VIEW.dDown == FALSE
    OCall xsi.SortSet, pList, eax, TRUE
  .else
    OCall xsi.SortSet, pList, -1, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SortSet
; Purpose:    Sort a list. The selected stations stay selected and the current one visible.
; Arguments:  Arg1: -> LIST_VIEW.
;             Arg2: Column, -1 = own order.
;             Arg3: TRUE = descending.
; Return:     Nothing.

Method Application.SortSet, uses xbx xdi xsi, pList:POINTER, sdColumn:SDWORD, dDown:DWORD
  SetObject xsi
  mov xdi, pList
  m2m [xdi].LIST_VIEW.sdSort, sdColumn, eax
  m2m [xdi].LIST_VIEW.dDown, dDown, eax
  invoke SortArrow, xdi
  .if [xdi].LIST_VIEW.dKind == LV_STATIONS
    .if [xsi].dRows != 0
      OCall xsi.GetSelected
      mov ebx, eax
      mov [xsi].dFilling, TRUE                          ;The user selects nothing
      OCall xsi.SortRows
      OCall xsi.SelectStation, ebx
      invoke InvalidateRect, [xsi].hList, NULL, TRUE
      mov [xsi].dFilling, FALSE
    .endif
  .else
    invoke SendMessage, [xdi].LIST_VIEW.hList, LVM_SORTITEMSEX, xdi, offset SortItemProc
    invoke SendMessage, [xdi].LIST_VIEW.hList, LVM_GETNEXTITEM, -1, LVNI_FOCUSED
    .if eax != -1
      mov ebx, eax
      invoke SendMessage, [xdi].LIST_VIEW.hList, LVM_ENSUREVISIBLE, xbx, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  RowBefore
; Purpose:    Return if a station comes before another one in the station list.
; Arguments:  Arg1: -> LIST_VIEW of the station list.
;             Arg2: -> Stations.
;             Arg3: Index of the first station.
;             Arg4: Index of the second station.
; Return:     eax = TRUE or FALSE.

RowBefore proc uses xbx xdi xsi pList:POINTER, pStations:POINTER, dFirst:DWORD, dSecond:DWORD
  local pText:PSTRING, pText2:PSTRING

  mov xsi, pList
  .if [xsi].LIST_VIEW.sdSort != -1
    imul ebx, dFirst, sizeof(STATION)
    add xbx, pStations
    imul edi, dSecond, sizeof(STATION)
    add xdi, pStations
    mov pText, $invoke(StationText, xbx, [xsi].LIST_VIEW.sdSort)
    mov pText2, $invoke(StationText, xdi, [xsi].LIST_VIEW.sdSort)
    invoke SortCompare, pText, addr [xbx].STATION.cName, pText2, addr [xdi].STATION.cName, \
                        [xsi].LIST_VIEW.dDown
    .if eax != 0
      shr eax, 31                                       ;1 = negative
      ret
    .endif
  .endif
  xor eax, eax
  mov ecx, dFirst
  .if ecx < dSecond
    inc eax
  .endif
  ret
RowBefore endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.SortRows
; Purpose:    Sort pRows, the stations that pass the filter.
; Arguments:  None.
; Return:     Nothing.
; Note:       Binary insertion: few comparisons, and there are not more than MAX_STATIONS rows.

Method Application.SortRows, uses xbx xdi xsi
  local dStation:DWORD, dLow:DWORD, dHigh:DWORD

  SetObject xsi
  mov ebx, 1
  .while ebx < [xsi].dRows
    mov xcx, [xsi].pRows
    m2m dStation, [xcx + sizeof(DWORD)*xbx], eax
    m2z dLow
    mov dHigh, ebx
    .while TRUE
      mov eax, dLow
      .break .if eax >= dHigh
      add eax, dHigh
      shr eax, 1
      mov edi, eax                                      ;edi = row in the middle
      mov xcx, [xsi].pRows
      mov eax, [xcx + sizeof(DWORD)*xdi]
      invoke RowBefore, addr [xsi].Lists, [xsi].pStations, dStation, eax
      .if eax != FALSE
        mov dHigh, edi
      .else
        inc edi
        mov dLow, edi
      .endif
    .endw
    mov edi, dLow
    mov eax, ebx
    sub eax, edi
    .if eax != 0
      shl eax, 2                                        ;BYTEs
      mov xcx, [xsi].pRows
      lea xdx, [xcx + sizeof(DWORD)*xdi]
      lea xcx, [xdx + sizeof(DWORD)]
      invoke MemShift, xcx, xdx, eax
      mov xcx, [xsi].pRows
      mov eax, dStation
      mov [xcx + sizeof(DWORD)*xdi], eax
    .endif
    inc ebx
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SelectStation
; Purpose:    Select a station in the station list and make it visible. dFilling must be TRUE.
; Arguments:  Arg1: Station index. If the filter hides it, the first row is selected.
; Return:     Nothing.

Method Application.SelectStation, uses xbx xsi, dStation:DWORD
  local Item:LVITEM

  SetObject xsi
  mov Item.stateMask, LVIS_SELECTED or LVIS_FOCUSED
  m2z Item.state
  invoke SendMessage, [xsi].hList, LVM_SETITEMSTATE, -1, addr Item
  .if [xsi].dRows != 0
    xor ebx, ebx
    mov xcx, [xsi].pRows
    mov eax, dStation
    .while eax != [xcx + sizeof(DWORD)*xbx]
      inc ebx
      .if ebx == [xsi].dRows
        xor ebx, ebx
        .break
      .endif
    .endw
    invoke SelectItem, [xsi].hList, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SortResults
; Purpose:    Move a new station that was added at the end to its place in the sorted list. The rows
;             that the user sees do not move.
; Arguments:  None.
; Return:     Nothing.

Method Application.SortResults, uses xbx xdi xsi
  local pTop:POINTER, dTop:DWORD, Rct:RECT

  SetObject xsi
  .if [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)].sdSort != -1
    mov xdi, [xsi].hResults
    mov dTop, $32($invoke(SendMessage, xdi, LVM_GETTOPINDEX, 0, 0))
    mov pTop, $invoke(ResultItem, xdi, dTop)
    invoke SendMessage, xdi, WM_SETREDRAW, FALSE, 0
    lea xbx, [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)]
    invoke SendMessage, xdi, LVM_SORTITEMSEX, xbx, offset SortItemProc
    mov ebx, dTop
    .while TRUE
      invoke ResultItem, xdi, ebx
      .break .if xax == NULL || xax == pTop
      inc ebx
    .endw
    .if xax != NULL && ebx != dTop
      mov Rct.left, LVIR_BOUNDS
      invoke SendMessage, xdi, LVM_GETITEMRECT, 0, addr Rct
      mov eax, Rct.bottom
      sub eax, Rct.top
      sub ebx, dTop
      imul ebx, eax
      invoke SendMessage, xdi, LVM_SCROLL, 0, xbx
    .endif
    invoke SendMessage, xdi, WM_SETREDRAW, TRUE, 0
    invoke InvalidateRect, xdi, NULL, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SortCommand
; Purpose:    Menu "Sort by".
; Arguments:  Arg1: IDM_SORT_xxx.
; Return:     Nothing.

Method Application.SortCommand, uses xbx xsi, dCommand:DWORD
  SetObject xsi
  mov xbx, $OCall(xsi.CurrentList)
  mov eax, dCommand
  .if eax == IDM_SORT_DOWN
    mov eax, [xbx].LIST_VIEW.dDown
    xor eax, TRUE
    OCall xsi.SortSet, xbx, [xbx].LIST_VIEW.sdSort, eax
  .else
    sub eax, IDM_SORT_OWN + 1                           ;-1 = own order
    .if eax != [xbx].LIST_VIEW.sdSort
      OCall xsi.SortSet, xbx, eax, FALSE
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.SortMenu
; Purpose:    Set texts and marks of the menu "Sort by" when it opens. Other menus ignore it.
; Arguments:  Arg1: Popup menu HANDLE.
; Return:     Nothing.

Method Application.SortMenu, uses xbx xdi xsi, hPopup:HMENU
  local pText:PSTRING, dCommand:DWORD

  SetObject xsi
  mov xdi, $OCall(xsi.CurrentList)
  xor ebx, ebx
  .while ebx <= LIST_COLS
    mov eax, IDM_SORT_OWN
    add eax, ebx
    mov dCommand, eax
    imul eax, [xdi].LIST_VIEW.dKind, LIST_COLS + 1
    add eax, ebx
    lea xcx, SortTexts
    m2m pText, [xcx + sizeof(POINTER)*xax], xdx
    OCall [xsi].Menus::RadioXMenu.SetItem, hPopup, dCommand, pText, NULL, 0
    mov ecx, MF_BYCOMMAND or MF_UNCHECKED
    mov eax, [xdi].LIST_VIEW.sdSort
    inc eax
    .if eax == ebx
      mov ecx, MF_BYCOMMAND or MF_CHECKED
    .endif
    mov eax, ecx
    invoke CheckMenuItem, hPopup, dCommand, eax
    inc ebx
  .endw
  mov ebx, MF_BYCOMMAND or MF_UNCHECKED
  .if [xdi].LIST_VIEW.dDown != FALSE
    mov ebx, MF_BYCOMMAND or MF_CHECKED
  .endif
  invoke CheckMenuItem, hPopup, IDM_SORT_DOWN, ebx
MethodEnd
