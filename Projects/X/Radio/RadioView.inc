; ==================================================================================================
; Title:      RadioView.inc
; Author:     G. Friedrich
; Version:    See Radio.asm
; Purpose:    Application object, seventh part: the window opens as it was closed.
; Notes:      - Radio.ini, section [View]: selected station, first visible row, control with the focus,
;               name in the display and what Play means. Stations are found by name and address, the row
;               numbers are only used if a station no longer exists.
;             - Filter, sorting, columns, size and position are in the section [Settings].
;             - Radio_Found.txt is beside Radio.ini. It exists only while the new stations are shown:
;               UTF-16 text, one line per station, fields separated by tabs. The first line has the
;               version, the second one the search and the last one the number of stations.
;               If anything in it is wrong, the whole file is ignored and the station list is shown.
;             - All settings are written to a copy of Radio.ini, which then replaces it.
; ==================================================================================================


FOUND_MAX_ROWS    equ   2000                            ;New stations kept
FOUND_MAX_FILE    equ   4*1024*1024                     ;BYTEs
FOUND_ROW_CHARS   equ   MAX_NAME_CHARS + MAX_FOUND_URL + MAX_STYLE_CHARS + 80
FOUND_FIELDS      equ   8                               ;Flags, order, bitrate, country code, codec,
                                                        ;  style, name, address
;Flags of a row
FRF_HLS           equ   1
FRF_ADDED         equ   2                               ;In the list of the user
FRF_SELECTED      equ   4
FRF_FOCUSED       equ   8
FRF_TOP           equ   10h                             ;First visible row
FRF_ALL           equ   1Fh

CStr szView,        "View"
CStr szFoundFile,   "Radio_Found.txt"
CStr szFoundTemp,   "Radio_Found.tmp"
CStr szFoundTitle,  "Radio new stations", 9, "1"
CStr szFoundEnd,    "End"

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  ViewPath
; Purpose:    Return the path of a file beside Radio.ini.
; Arguments:  Arg1: -> Path of Radio.ini.
;             Arg2: -> File name.
;             Arg3: -> Buffer for MAX_PATH characters.
; Return:     Nothing.

ViewPath proc pIni:PSTRING, pName:PSTRING, pBuffer:PSTRING
  invoke StrCCopy, pBuffer, pIni, MAX_PATH - 20
  invoke StrRScan, pBuffer, "\"
  .if xax != NULL
    m2z CHR ptr [xax + sizeof(CHR)]
  .endif
  invoke StrCat, pBuffer, pName
  ret
ViewPath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewCopy
; Purpose:    Copy a text. Control characters become spaces, so it stays one field.
; Arguments:  Arg1: -> Buffer.
;             Arg2: -> Text.
;             Arg3: Character that follows the text.
; Return:     xax -> Behind this character.

ViewCopy proc pBuffer:PSTRING, pText:PSTRING, dNext:DWORD
  mov xdx, pBuffer
  mov xcx, pText
  .while CHR ptr [xcx] != 0
    movzx eax, CHR ptr [xcx]
    .if eax < 32
      mov eax, 32
    .endif
    mov CHR ptr [xdx], ax
    add xcx, sizeof(CHR)
    add xdx, sizeof(CHR)
  .endw
  mov eax, dNext
  mov CHR ptr [xdx], ax
  lea xax, [xdx + sizeof(CHR)]
  ret
ViewCopy endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewField
; Purpose:    Copy a field of a line.
; Arguments:  Arg1: -> Line.
;             Arg2: Field index.
;             Arg3: -> Buffer.
;             Arg4: Size of the buffer in characters.
; Return:     eax = TRUE if the field exists and is not too long.

ViewField proc uses xbx xdi pLine:PSTRING, dIndex:DWORD, pBuffer:PSTRING, dChars:DWORD
  mov xbx, pLine
  mov xdi, pBuffer
  m2z CHR ptr [xdi]
  mov ecx, dIndex
  .while ecx != 0
    movzx eax, CHR ptr [xbx]
    .if eax == 0
      ret
    .endif
    .if eax == 9
      dec ecx
    .endif
    add xbx, sizeof(CHR)
  .endw
  mov ecx, dChars
  .while TRUE
    movzx eax, CHR ptr [xbx]
    .break .if eax == 0 || eax == 9
    .if ecx < 2 || eax < 32
      xor eax, eax
      ret
    .endif
    mov CHR ptr [xdi], ax
    add xbx, sizeof(CHR)
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  m2z CHR ptr [xdi]
  mov eax, TRUE
  ret
ViewField endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewNumber
; Purpose:    Return the number in a field.
; Arguments:  Arg1: -> Line.
;             Arg2: Field index.
;             Arg3: Largest value.
; Return:     eax = Number or -1 if it is not right.

ViewNumber proc uses xbx pLine:PSTRING, dIndex:DWORD, dMax:DWORD
  local cText[10]:CHR

  invoke ViewField, pLine, dIndex, addr cText, lengthof(cText)
  .if eax == FALSE || cText[0] == 0
    mov eax, -1
    ret
  .endif
  lea xbx, cText
  xor eax, eax
  .while CHR ptr [xbx] != 0
    movzx ecx, CHR ptr [xbx]
    .if ecx < "0" || ecx > "9"
      mov eax, -1
      ret
    .endif
    imul eax, eax, 10
    lea eax, [eax + ecx - "0"]
    add xbx, sizeof(CHR)
  .endw
  .if eax > dMax
    mov eax, -1
  .endif
  ret
ViewNumber endp

; --------------------------------------------------------------------------------------------------
; Procedure:  ViewTop
; Purpose:    Scroll a list, so that a row is the first visible one.
; Arguments:  Arg1: ListView HANDLE.
;             Arg2: Row.
; Return:     Nothing.

ViewTop proc uses xbx hListView:HWND, dRow:DWORD
  local Rct:RECT

  mov ebx, dRow
  sub ebx, $32($invoke(SendMessage, hListView, LVM_GETTOPINDEX, 0, 0))
  .if ebx != 0
    mov Rct.left, LVIR_BOUNDS
    invoke SendMessage, hListView, LVM_GETITEMRECT, 0, addr Rct
    .if eax != FALSE
      mov eax, Rct.bottom
      sub eax, Rct.top
      imul eax, ebx
      if TARGET_BITNESS eq 64
        cdqe
      endif
      mov xbx, xax
      invoke SendMessage, hListView, LVM_SCROLL, 0, xbx
    .endif
  .endif
  ret
ViewTop endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SameSection
; Purpose:    Compare a section of two INI files.
; Arguments:  Arg1: -> Path of the first file.
;             Arg2: -> Path of the second file.
;             Arg3: -> Section name.
; Return:     eax = TRUE if equal.

SameSection proc uses xbx xdi xsi pFile1:PSTRING, pFile2:PSTRING, pSection:PSTRING
  local pText1:PSTRING, pText2:PSTRING

  xor ebx, ebx
  mov pText1, $invoke(LoadSection, pFile1, pSection)
  mov pText2, $invoke(LoadSection, pFile2, pSection)
  .if xax != NULL && pText1 != NULL
    mov xdi, xax
    mov xsi, pText1
    .while TRUE
      movzx eax, CHR ptr [xsi]
      movzx ecx, CHR ptr [xdi]
      .break .if eax != ecx
      .if eax == 0 && CHR ptr [xsi + sizeof(CHR)] == 0
        .if CHR ptr [xdi + sizeof(CHR)] == 0
          inc ebx
        .endif
        .break
      .endif
      add xsi, sizeof(CHR)
      add xdi, sizeof(CHR)
    .endw
  .endif
  .if pText1 != NULL
    MemFree pText1
  .endif
  .if pText2 != NULL
    MemFree pText2
  .endif
  mov eax, ebx
  ret
SameSection endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.SaveSettings
; Purpose:    Save the settings and the view.
; Arguments:  None.
; Return:     Nothing.
; Note:       Radio.ini is replaced at once by a complete file. Only if that is not possible, it is
;             changed directly.
;             Without a station list nothing is saved. A Radio.ini without stations would hide the list
;             that the user puts into the folder afterwards.

Method Application.SaveSettings, uses xbx xdi xsi
  local cReal[MAX_PATH]:CHR, hFile:HANDLE

  SetObject xsi
  .if [xsi].dListState == LIST_NOT_COPIED
    OCall xsi.IniReady                                  ;Perhaps it is possible now
  .endif
  .if [xsi].dListState != LIST_OK
    invoke GetFileAttributes, addr [xsi].cIniFile
    .if eax == INVALID_FILE_ATTRIBUTES
      ExitMethod
    .endif
  .endif
  OCall xsi.FoundSave
  xor ebx, ebx                                          ;ebx = TRUE: Radio.ini was replaced
  invoke StrCopy, addr cReal, addr [xsi].cIniFile
  invoke GetFileAttributes, addr cReal
  .if eax != INVALID_FILE_ATTRIBUTES && !(eax & FILE_ATTRIBUTE_READONLY)
    invoke StrCat, addr [xsi].cIniFile, $OfsCStr(".tmp")
    invoke CopyFile, addr cReal, addr [xsi].cIniFile, FALSE
    .if eax != FALSE
      OCall xsi.SaveValues
      mov hFile, $invoke(CreateFile, addr [xsi].cIniFile, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, \
                                     FILE_ATTRIBUTE_NORMAL, 0)
      .if xax != INVALID_HANDLE_VALUE
        invoke FlushFileBuffers, hFile
        invoke CloseHandle, hFile
      .endif
      invoke SameSection, addr cReal, addr [xsi].cIniFile, offset szStations
      .if eax != FALSE                                  ;The disk was not full
        mov edi, 10
        .while edi != 0                                 ;A virus scanner may look at it
          invoke MoveFileEx, addr [xsi].cIniFile, addr cReal, \
                             MOVEFILE_REPLACE_EXISTING or MOVEFILE_WRITE_THROUGH
          mov ebx, eax
          .break .if eax != FALSE
          invoke Sleep, 30
          dec edi
        .endw
      .endif
      .if ebx == FALSE
        invoke DeleteFile, addr [xsi].cIniFile
      .endif
    .endif
    invoke StrCopy, addr [xsi].cIniFile, addr cReal
  .endif
  .if ebx == FALSE
    OCall xsi.SaveValues
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ViewWrite
; Purpose:    Write a text to Radio.ini. The quotes keep spaces and quotes at its ends.
; Arguments:  Arg1: -> Section name.
;             Arg2: -> Key.
;             Arg3: -> Text.
; Return:     Nothing.

Method Application.ViewWrite, uses xsi, pSection:PSTRING, pKey:PSTRING, pText:PSTRING
  local cText[MAX_ENTRY_CHARS + 8]:CHR

  SetObject xsi
  mov cText[0], '"'
  m2z cText[sizeof(CHR)]
  invoke StrCCat, addr cText, pText, MAX_ENTRY_CHARS
  invoke StrCat, addr cText, offset szQuote
  invoke WritePrivateProfileString, pSection, pKey, addr cText, addr [xsi].cIniFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ViewStation
; Purpose:    Write a station and its row to the section [View].
; Arguments:  Arg1: -> Key of the station.
;             Arg2: Station index or -1.
;             Arg3: -> Key of the row.
;             Arg4: Row or -1.
; Return:     Nothing.

Method Application.ViewStation, uses xbx xsi, pKey:PSTRING, dStation:DWORD, pRowKey:PSTRING, dRow:DWORD
  local cText[MAX_ENTRY_CHARS]:CHR

  SetObject xsi
  m2z cText[0]
  OCall xsi.GetStation, dStation
  .if xax != NULL
    mov xbx, xax
    invoke StrCopy, addr cText, addr [xbx].STATION.cName
    invoke StrCat, addr cText, $OfsCStr("|")
    invoke StrCat, addr cText, addr [xbx].STATION.cURL
  .endif
  OCall xsi.ViewWrite, offset szView, pKey, addr cText
  mov ebx, dRow
  inc ebx                                               ;0 = none
  invoke wsprintf, addr cText, $OfsCStr("%u"), ebx
  invoke WritePrivateProfileString, offset szView, pRowKey, addr cText, addr [xsi].cIniFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ViewSave
; Purpose:    Write the view to Radio.ini. Called by SaveValues.
; Arguments:  None.
; Return:     Nothing.

Method Application.ViewSave, uses xbx xdi xsi
  local cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  invoke GetDlgItemText, [xsi].hWnd, IDC_NAME, addr cText, lengthof(cText)
  OCall xsi.ViewWrite, offset szSettings, $OfsCStr("FilterName"), addr cText

  mov ebx, $32($invoke(SendMessage, [xsi].hList, LVM_GETNEXTITEM, -1, LVNI_SELECTED))
  OCall xsi.ViewStation, $OfsCStr("Selected"), [xsi].sdSelected, $OfsCStr("SelectedRow"), ebx
  mov ebx, $32($invoke(SendMessage, [xsi].hList, LVM_GETTOPINDEX, 0, 0))
  OCall xsi.RowStation, ebx
  mov edi, eax
  OCall xsi.ViewStation, $OfsCStr("Top"), edi, $OfsCStr("TopRow"), ebx
  OCall xsi.ViewWrite, offset szView, $OfsCStr("Display"), addr [xsi].Display.cStation

  xor ebx, ebx                                          ;See dUseList and dUseOther
  .if [xsi].dUseList != FALSE
    or ebx, 1
  .endif
  .if [xsi].dUseOther != FALSE
    or ebx, 2
  .endif
  invoke wsprintf, addr cText, $OfsCStr("%u"), ebx
  invoke WritePrivateProfileString, offset szView, $OfsCStr("Play"), addr cText, addr [xsi].cIniFile
  invoke wsprintf, addr cText, $OfsCStr("%u"), [xsi].dFocus
  invoke WritePrivateProfileString, offset szView, $OfsCStr("Focus"), addr cText, addr [xsi].cIniFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ViewFind
; Purpose:    Read a station of the section [View] and find it in the list.
; Arguments:  Arg1: -> Key.
; Return:     eax = Station index or -1. Name and address decide, then the address, then the name.

Method Application.ViewFind, uses xbx xdi xsi, pKey:PSTRING
  local cText[MAX_ENTRY_CHARS]:CHR, pURL:PSTRING, dURL:DWORD, dName:DWORD, dIndex:DWORD

  SetObject xsi
  mov dURL, -1
  mov dName, -1
  invoke GetPrivateProfileString, offset szView, pKey, $OfsCStr(""), addr cText, lengthof(cText), \
                                  addr [xsi].cIniFile
  invoke StrLScan, addr cText, "|"
  .if xax != NULL
    m2z CHR ptr [xax]
    add xax, sizeof(CHR)
    mov pURL, xax
    m2z dIndex
    .while TRUE
      OCall xsi.GetStation, dIndex
      .break .if xax == NULL
      mov xdi, xax
      mov ebx, $32($invoke(StrComp, addr [xdi].STATION.cName, addr cText))
      invoke StrComp, addr [xdi].STATION.cURL, pURL
      .if eax == 0
        .if ebx == 0
          mov eax, dIndex
          ExitMethod
        .endif
        .if dURL == -1
          m2m dURL, dIndex, eax
        .endif
      .elseif ebx == 0 && dName == -1
        m2m dName, dIndex, eax
      .endif
      inc dIndex
    .endw
  .endif
  mov eax, dURL
  .if eax == -1
    mov eax, dName
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ViewRestore
; Purpose:    Show the view of the last session. Called by CtlsSet after the player was started and
;             before the window is shown.
; Arguments:  None.
; Return:     Nothing.
; Note:       Without the section [View] only the station list is shown, as before.

Method Application.ViewRestore, uses xbx xdi xsi
  local Item:LVITEM, dPlay:DWORD, cText[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov dPlay, $32($invoke(GetPrivateProfileInt, offset szView, $OfsCStr("Play"), -1, addr [xsi].cIniFile))
  .if eax != -1
    .if [xsi].dAutoPlay == FALSE                        ;The status is "Stopped", there is no song
      invoke GetPrivateProfileString, offset szView, $OfsCStr("Display"), $OfsCStr(""), addr cText, \
                                      lengthof(cText), addr [xsi].cIniFile
      .if eax != 0
        OCall [xsi].Display::RadioDisplay.SetStation, addr cText
      .endif
    .endif

    ;Selected station. Another station can be the last played one
    mov [xsi].dFilling, TRUE
    mov ebx, $32($invoke(GetPrivateProfileInt, offset szView, $OfsCStr("SelectedRow"), 0, addr [xsi].cIniFile))
    OCall xsi.ViewFind, $OfsCStr("Selected")
    .if eax == -1 && ebx != 0 && [xsi].dRows != 0       ;It was removed: the one at its place
      mov eax, ebx
      .if eax > [xsi].dRows
        mov eax, [xsi].dRows
      .endif
      dec eax
      OCall xsi.RowStation, eax
    .endif
    .if eax != -1
      mov [xsi].sdSelected, eax
    .endif
    OCall xsi.SelectStation, [xsi].sdSelected
    .if ebx == 0                                        ;Nothing was selected
      mov Item.stateMask, LVIS_SELECTED
      m2z Item.state
      invoke SendMessage, [xsi].hList, LVM_SETITEMSTATE, -1, addr Item
    .endif

    ;First visible row
    mov edi, $32($invoke(GetPrivateProfileInt, offset szView, $OfsCStr("TopRow"), 0, addr [xsi].cIniFile))
    OCall xsi.ViewFind, $OfsCStr("Top")
    .if eax != -1
      xor ebx, ebx
      .while ebx < [xsi].dRows
        mov xcx, [xsi].pRows
        .if eax == [xcx + sizeof(DWORD)*xbx]
          lea edi, [ebx + 1]
          .break
        .endif
        inc ebx
      .endw
    .endif
    .if edi != 0 && edi <= [xsi].dRows
      dec edi
      invoke ViewTop, [xsi].hList, edi
    .endif
    mov [xsi].dFilling, FALSE

    ;What Play means
    mov eax, dPlay
    and eax, 1
    mov [xsi].dUseList, eax
    mov [xsi].dUseOther, FALSE
    .if (dPlay & 2) && [xsi].dPreview != FALSE
      mov [xsi].dUseOther, TRUE
    .endif
  .endif

  OCall xsi.FoundLoad

  ;Focus
  OCall xsi.FocusView
  .if [xsi].dCompact == FALSE
    mov edi, $32($invoke(GetPrivateProfileInt, offset szView, $OfsCStr("Focus"), 0, addr [xsi].cIniFile))
    .if edi != 0 && edi != IDC_DISPLAY
      mov xbx, $invoke(GetDlgItem, [xsi].hWnd, edi)
      .if xbx != 0
        invoke GetWindowLong, xbx, GWL_STYLE
        and eax, WS_VISIBLE or WS_DISABLED or WS_TABSTOP
        .if eax == WS_VISIBLE or WS_TABSTOP             ;The dialog itself is not visible yet
          invoke SendMessage, [xsi].hWnd, WM_NEXTDLGCTL, xbx, TRUE
          .if edi == IDC_NAME
            mov ebx, $32($invoke(SendDlgItemMessage, [xsi].hWnd, IDC_NAME, WM_GETTEXTLENGTH, 0, 0))
            invoke SendDlgItemMessage, [xsi].hWnd, IDC_NAME, EM_SETSEL, xbx, xbx
          .endif
        .endif
      .endif
    .endif
  .endif
  OCall xsi.ViewFocus
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ViewFocus
; Purpose:    Remember the control with the focus. It has none any more when the window is closed.
; Arguments:  None.
; Return:     Nothing.

Method Application.ViewFocus, uses xbx xsi
  SetObject xsi
  invoke GetFocus
  .if xax != 0
    mov xbx, xax
    invoke GetParent, xbx
    .if xax == [xsi].hWnd
      invoke GetDlgCtrlID, xbx
      mov [xsi].dFocus, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FoundDelete
; Purpose:    Delete the file of the new stations.
; Arguments:  None.
; Return:     Nothing.

Method Application.FoundDelete, uses xsi
  local cFile[MAX_PATH]:CHR

  SetObject xsi
  invoke ViewPath, addr [xsi].cIniFile, offset szFoundFile, addr cFile
  invoke DeleteFile, addr cFile
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FoundSave
; Purpose:    Write the new stations to their file, or delete it if they are not shown.
; Arguments:  None.
; Return:     Nothing.

Method Application.FoundSave, uses xbx xdi xsi
  local hFile:HANDLE, pData:POINTER, dBytes:DWORD, dWritten:DWORD, dRow:DWORD, dRows:DWORD
  local dFlags:DWORD, dTop:DWORD, dState:DWORD
  local cFile[MAX_PATH]:CHR, cTemp[MAX_PATH]:CHR, cName[MAX_NAME_CHARS]:CHR

  SetObject xsi
  mov xbx, [xsi].pSearch
  .if [xsi].dResults == FALSE || xbx == NULL
    OCall xsi.FoundDelete
    ExitMethod
  .endif
  mov dRows, $32($invoke(SendMessage, [xsi].hResults, LVM_GETITEMCOUNT, 0, 0))
  .if eax > FOUND_MAX_ROWS
    mov dRows, FOUND_MAX_ROWS
  .endif
  mov dTop, $32($invoke(SendMessage, [xsi].hResults, LVM_GETTOPINDEX, 0, 0))
  mov eax, dRows
  inc eax
  imul eax, eax, FOUND_ROW_CHARS*sizeof(CHR)
  MemAlloc eax
  .if xax == NULL
    OCall xsi.FoundDelete                               ;It would be an old one
    ExitMethod
  .endif
  mov pData, xax
  mov CHR ptr [xax], 0FEFFh
  lea xdi, [xax + sizeof(CHR)]
  invoke StrCopy, xdi, offset szFoundTitle
  invoke StrLength, xdi
  lea xdi, [xdi + sizeof(CHR)*xax]
  mov CHR ptr [xdi], 13
  mov CHR ptr [xdi + sizeof(CHR)], 10
  add xdi, 2*sizeof(CHR)

  ;The search: result, round, sorted column + 1, descending, country, style, name
  mov eax, [xbx].SEARCH_JOB.Job.dResult
  .if [xsi].dSearching != FALSE
    mov eax, SRR_CANCEL                                 ;It ends with the program
  .endif
  mov dState, eax
  mov eax, [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)].sdSort
  inc eax
  mov dFlags, eax
  invoke wsprintf, xdi, $OfsCStr("%u", 9, "%u", 9, "%u", 9, "%u", 9), dState, [xbx].SEARCH_JOB.dRound, \
                   dFlags, [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)].dDown
  lea xdi, [xdi + sizeof(CHR)*xax]
  mov xdi, $invoke(ViewCopy, xdi, addr [xbx].SEARCH_JOB.cCountryName, 9)
  mov xdi, $invoke(ViewCopy, xdi, addr [xbx].SEARCH_JOB.cStyleName, 9)
  invoke GetDlgItemText, [xsi].hWnd, IDC_NAME, addr cName, lengthof(cName)
  mov xdi, $invoke(ViewCopy, xdi, addr cName, 13)       ;Each change of it ends the view
  mov CHR ptr [xdi], 10
  add xdi, sizeof(CHR)

  m2z dRow
  .while TRUE
    mov eax, dRow
    .break .if eax >= dRows
    mov xbx, $invoke(ResultItem, [xsi].hResults, dRow)
    .break .if xbx == NULL
    m2z dFlags
    .if [xbx].FOUND_STATION.dFlags & FSF_HLS
      or dFlags, FRF_HLS
    .endif
    .if [xbx].FOUND_STATION.dAdded != 0
      or dFlags, FRF_ADDED
    .endif
    mov eax, dRow
    .if eax == dTop
      or dFlags, FRF_TOP
    .endif
    invoke SendMessage, [xsi].hResults, LVM_GETITEMSTATE, dRow, LVIS_SELECTED or LVIS_FOCUSED
    .if eax & LVIS_SELECTED
      or dFlags, FRF_SELECTED
    .endif
    .if eax & LVIS_FOCUSED
      or dFlags, FRF_FOCUSED
    .endif
    invoke wsprintf, xdi, $OfsCStr("%u", 9, "%u", 9, "%u", 9), dFlags, [xbx].FOUND_STATION.dOrder, \
                     [xbx].FOUND_STATION.dBitrate
    lea xdi, [xdi + sizeof(CHR)*xax]
    mov xdi, $invoke(ViewCopy, xdi, addr [xbx].FOUND_STATION.cCountry, 9)
    mov xdi, $invoke(ViewCopy, xdi, addr [xbx].FOUND_STATION.cCodec, 9)
    mov xdi, $invoke(ViewCopy, xdi, addr [xbx].FOUND_STATION.cStyle, 9)
    mov xdi, $invoke(ViewCopy, xdi, addr [xbx].FOUND_STATION.cName, 9)
    mov xdi, $invoke(ViewCopy, xdi, addr [xbx].FOUND_STATION.cURL, 13)
    mov CHR ptr [xdi], 10
    add xdi, sizeof(CHR)
    inc dRow
  .endw
  invoke wsprintf, xdi, $OfsCStr("%s", 9, "%u", 13, 10), offset szFoundEnd, dRow
  lea xdi, [xdi + sizeof(CHR)*xax]
  sub xdi, pData
  mov dBytes, edi

  xor ebx, ebx                                          ;ebx = TRUE: written
  m2z dWritten
  invoke ViewPath, addr [xsi].cIniFile, offset szFoundFile, addr cFile
  invoke ViewPath, addr [xsi].cIniFile, offset szFoundTemp, addr cTemp
  mov hFile, $invoke(CreateFile, addr cTemp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0)
  .if xax != INVALID_HANDLE_VALUE
    invoke WriteFile, hFile, pData, dBytes, addr dWritten, NULL
    mov ebx, eax
    mov ecx, dWritten
    .if ecx != dBytes
      xor ebx, ebx
    .endif
    invoke CloseHandle, hFile
    .if ebx != FALSE
      invoke MoveFileEx, addr cTemp, addr cFile, MOVEFILE_REPLACE_EXISTING or MOVEFILE_WRITE_THROUGH
      mov ebx, eax
    .endif
    .if ebx == FALSE
      invoke DeleteFile, addr cTemp
    .endif
  .endif
  .if ebx == FALSE
    OCall xsi.FoundDelete
  .endif
  MemFree pData
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  FoundRead
; Purpose:    Read and check a line of the file, as if the station came from the directory.
; Arguments:  Arg1: -> Line.
;             Arg2: Number of stations.
;             Arg3: -> FOUND_STATION, filled with zeros.
;             Arg4: -> FRF_xxx flags.
; Return:     eax = TRUE if everything is right.

FoundRead proc uses xbx xdi pLine:PSTRING, dCount:DWORD, pStation:PFOUND_STATION, pFlags:POINTER
  local cText[MAX_FOUND_URL]:CHR

  mov xbx, pStation
  invoke ViewField, pLine, FOUND_FIELDS, addr cText, lengthof(cText)
  .if eax != FALSE                                      ;Too many fields
    jmp @@Bad
  .endif
  invoke ViewNumber, pLine, 0, FRF_ALL
  .if eax == -1
    jmp @@Bad
  .endif
  mov xcx, pFlags
  mov [xcx], eax
  .if eax & FRF_HLS
    or [xbx].FOUND_STATION.dFlags, FSF_HLS
  .endif
  mov edi, dCount
  dec edi
  invoke ViewNumber, pLine, 1, edi
  mov [xbx].FOUND_STATION.dOrder, eax
  .if eax == -1
    jmp @@Bad
  .endif
  invoke ViewNumber, pLine, 2, 999999999
  mov [xbx].FOUND_STATION.dBitrate, eax
  .if eax == -1
    jmp @@Bad
  .endif
  invoke ViewField, pLine, 3, addr [xbx].FOUND_STATION.cCountry, lengthof(FOUND_STATION.cCountry)
  mov edi, eax
  invoke ViewField, pLine, 4, addr [xbx].FOUND_STATION.cCodec, lengthof(FOUND_STATION.cCodec)
  and edi, eax
  invoke ViewField, pLine, 5, addr [xbx].FOUND_STATION.cStyle, lengthof(FOUND_STATION.cStyle)
  and edi, eax
  invoke ViewField, pLine, 6, addr [xbx].FOUND_STATION.cName, lengthof(FOUND_STATION.cName)
  and edi, eax
  invoke ViewField, pLine, 7, addr [xbx].FOUND_STATION.cURL, lengthof(FOUND_STATION.cURL)
  and edi, eax
  .if edi == FALSE || [xbx].FOUND_STATION.cName[0] == 0
    jmp @@Bad
  .endif
  invoke FdIsURL, addr [xbx].FOUND_STATION.cURL
  .if eax == FALSE
    jmp @@Bad
  .endif
  invoke FdIsTemporary, addr [xbx].FOUND_STATION.cURL
  .if eax != FALSE
    jmp @@Bad
  .endif
  mov eax, TRUE
  ret
@@Bad:
  xor eax, eax
  ret
FoundRead endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.FoundInList
; Purpose:    Find a new station in the list of the user.
; Arguments:  Arg1: -> FOUND_STATION.
;             Arg2: TRUE = the user has added it. Its address may be another one now.
; Return:     eax = Station index + 1 or 0.

Method Application.FoundInList, uses xbx xdi xsi, pStation:PFOUND_STATION, dWasAdded:DWORD
  local cKey[MAX_NAME_CHARS]:CHR, dIndex:DWORD

  SetObject xsi
  mov xbx, pStation
  m2z dIndex
  .while TRUE
    OCall xsi.GetStation, dIndex
    .break .if xax == NULL
    mov xdi, xax
    inc dIndex
    invoke StrComp, addr [xdi].STATION.cURL, addr [xbx].FOUND_STATION.cURL
    .if eax == 0
      mov eax, dIndex
      ExitMethod
    .endif
  .endw
  .if dWasAdded != FALSE
    invoke FdNormalize, addr [xbx].FOUND_STATION.cName, addr cKey
    m2z dIndex
    .while TRUE
      OCall xsi.GetStation, dIndex
      .break .if xax == NULL
      mov xdi, xax
      inc dIndex
      invoke StrComp, addr [xdi].STATION.cKey, addr cKey
      .if eax == 0
        mov eax, dIndex
        ExitMethod
      .endif
    .endw
  .endif
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FoundLoad
; Purpose:    Show the new stations of the last session, if there is a file.
; Arguments:  None.
; Return:     Nothing.
; Note:       The first pass only checks the file, so a damaged one changes nothing. A new search goes
;             on with the last page of the directory: its stations were perhaps not all tested.

Method Application.FoundLoad, uses xbx xdi xsi
  local hFile:HANDLE, dSize:DWORD, dRead:DWORD, pData:POINTER, pRows:POINTER, dCount:DWORD, dRow:DWORD
  local dState:DWORD, dRound:DWORD, dSort:DWORD, dDown:DWORD, dFlags:DWORD, dTop:DWORD, dHash:DWORD
  local pItem:POINTER, pTop:POINTER, Item:LVITEM
  local cFile[MAX_PATH]:CHR, cCountry[MAX_COUNTRY_CHARS]:CHR, cStyle[MAX_STYLE_CHARS]:CHR
  local cName[MAX_NAME_CHARS]:CHR, cText[16]:CHR

  SetObject xsi
  invoke ViewPath, addr [xsi].cIniFile, offset szFoundFile, addr cFile
  mov hFile, $invoke(CreateFile, addr cFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, \
                                 FILE_ATTRIBUTE_NORMAL, 0)
  .if xax == INVALID_HANDLE_VALUE
    ExitMethod
  .endif
  m2z pData
  m2z dRead
  mov dSize, $32($invoke(GetFileSize, hFile, NULL))
  .if eax >= 8 && eax <= FOUND_MAX_FILE && !(eax & 1)
    add eax, 4*sizeof(CHR)
    MemAlloc eax, MEM_INIT_ZERO
    mov pData, xax
    .if xax != NULL
      invoke ReadFile, hFile, pData, dSize, addr dRead, NULL
    .endif
  .endif
  invoke CloseHandle, hFile
  .if pData == NULL
    ExitMethod
  .endif
  m2z pItem
  mov eax, dRead
  mov xbx, pData
  .if eax != dSize || CHR ptr [xbx] != 0FEFFh
    jmp @@Exit
  .endif

  ;Lines: a zero in place of the line end, two at the end of the text
  shr eax, 1
  dec eax
  mov ecx, eax                                          ;ecx = characters behind the mark
  add xbx, sizeof(CHR)
  mov xdi, xbx
  xor edx, edx                                          ;edx = number of lines
  .while ecx != 0
    movzx eax, CHR ptr [xdi]
    .if eax == 0
      jmp @@Exit
    .elseif eax == 13
      .if CHR ptr [xdi + sizeof(CHR)] != 10 || xdi == xbx || CHR ptr [xdi - sizeof(CHR)] == 0
        jmp @@Exit                                      ;An empty line
      .endif
      m2z CHR ptr [xdi]
      m2z CHR ptr [xdi + sizeof(CHR)]
      add xdi, sizeof(CHR)
      dec ecx
      inc edx
    .endif
    add xdi, sizeof(CHR)
    dec ecx
  .endw
  .if edx < 3 || edx > FOUND_MAX_ROWS + 3 || CHR ptr [xdi - sizeof(CHR)] != 0
    jmp @@Exit
  .endif
  sub edx, 3
  mov dCount, edx

  ;Title and search
  invoke StrComp, xbx, offset szFoundTitle
  .if eax != 0
    jmp @@Exit
  .endif
  invoke StrLength, xbx
  lea xbx, [xbx + sizeof(CHR)*xax + 2*sizeof(CHR)]
  mov dState, $32($invoke(ViewNumber, xbx, 0, SRR_CANCEL))
  mov dRound, $32($invoke(ViewNumber, xbx, 1, SEARCH_MAX_ROUNDS))
  mov dSort, $32($invoke(ViewNumber, xbx, 2, LIST_COLS))
  mov dDown, $32($invoke(ViewNumber, xbx, 3, 1))
  .if dState == -1 || dRound == -1 || dSort == -1 || dDown == -1
    jmp @@Exit
  .endif
  mov edi, $32($invoke(ViewField, xbx, 4, addr cCountry, lengthof(cCountry)))
  invoke ViewField, xbx, 5, addr cStyle, lengthof(cStyle)
  and edi, eax
  invoke ViewField, xbx, 6, addr cName, lengthof(cName)
  and edi, eax
  .if edi == FALSE || (cCountry[0] == 0 && cStyle[0] == 0)
    jmp @@Exit
  .endif
  invoke StrLength, xbx
  lea xbx, [xbx + sizeof(CHR)*xax + 2*sizeof(CHR)]
  mov pRows, xbx

  ;First pass: check
  MemAlloc sizeof(FOUND_STATION)
  mov pItem, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  m2z dRow
  .while TRUE
    mov eax, dRow
    .break .if eax >= dCount
    invoke MemZero, pItem, sizeof(FOUND_STATION)
    invoke FoundRead, xbx, dCount, pItem, addr dFlags
    .if eax == FALSE
      jmp @@Exit
    .endif
    invoke StrLength, xbx
    lea xbx, [xbx + sizeof(CHR)*xax + 2*sizeof(CHR)]
    inc dRow
  .endw
  invoke ViewField, xbx, 0, addr cText, lengthof(cText)
  .if eax == FALSE
    jmp @@Exit
  .endif
  invoke StrComp, addr cText, offset szFoundEnd
  .if eax != 0
    jmp @@Exit
  .endif
  invoke ViewNumber, xbx, 1, FOUND_MAX_ROWS
  .if eax != dCount
    jmp @@Exit
  .endif

  ;The search, ready to go on
  invoke StrLRTrim, addr cName, addr cName
  OCall [xsi].Search::RadioSearch.New, addr cCountry, addr cStyle, addr cName, [xsi].Player.dHls
  .if xax == NULL
    jmp @@Exit
  .endif
  mov [xsi].pSearch, xax
  mov ecx, dState
  mov [xax].SEARCH_JOB.Job.dResult, ecx
  mov ecx, dRound
  .if ecx != 0
    dec ecx
  .endif
  mov [xax].SEARCH_JOB.dRound, ecx
  mov [xsi].dSearching, FALSE
  mov [xsi].dResults, TRUE

  ;Second pass: show
  m2z pTop
  m2z dRow
  mov xbx, pRows
  .while TRUE
    mov eax, dRow
    .break .if eax >= dCount
    MemAlloc sizeof(FOUND_STATION), MEM_INIT_ZERO
    .break .if xax == NULL
    mov xdi, xax
    invoke FoundRead, xbx, dCount, xdi, addr dFlags
    mov dHash, $32($invoke(SrHashURL, addr [xdi].FOUND_STATION.cURL))
    invoke SrIsSeen, [xsi].pSearch, dHash
    .if eax != FALSE
      MemFree xdi                                       ;Twice in the file
    .else
      invoke SrAddSeen, [xsi].pSearch, dHash
      mov dHash, $32($invoke(SrHashName, addr [xdi].FOUND_STATION.cName, addr [xdi].FOUND_STATION.cCountry))
      invoke SrAddSeen, [xsi].pSearch, dHash
      mov eax, dFlags
      and eax, FRF_ADDED
      OCall xsi.FoundInList, xdi, eax
      mov [xdi].FOUND_STATION.dAdded, eax
      OCall xsi.MoreInsert, [xsi].pSearch, xdi
      .if eax != -1
        mov dTop, eax                                   ;Row
        m2z Item.state
        .if dFlags & FRF_SELECTED
          or Item.state, LVIS_SELECTED
        .endif
        .if dFlags & FRF_FOCUSED
          or Item.state, LVIS_FOCUSED
        .endif
        .if Item.state != 0
          mov Item.stateMask, LVIS_SELECTED or LVIS_FOCUSED
          invoke SendMessage, [xsi].hResults, LVM_SETITEMSTATE, dTop, addr Item
        .endif
        .if dFlags & FRF_TOP
          mov pTop, xdi
        .endif
        ;The player has this one
        .if [xsi].dPreview != FALSE
          invoke StrComp, addr [xdi].FOUND_STATION.cURL, addr [xsi].cOtherURL
          .if eax == 0
            mov [xsi].pPreview, xdi
          .endif
        .elseif [xdi].FOUND_STATION.dAdded != 0
          mov eax, [xdi].FOUND_STATION.dAdded
          dec eax
          .if eax == [xsi].sdLast
            mov [xsi].pPreview, xdi
          .endif
        .endif
      .endif
    .endif
    invoke StrLength, xbx
    lea xbx, [xbx + sizeof(CHR)*xax + 2*sizeof(CHR)]
    inc dRow
  .endw

  ;The search ignores the stations of the user
  mov xdi, [xsi].pStations
  xor ebx, ebx
  .while ebx < [xsi].dStations
    invoke SrKnow, [xsi].pSearch, addr [xdi].STATION.cName, addr [xdi].STATION.cCountry, \
                   addr [xdi].STATION.cURL
    add xdi, sizeof(STATION)
    inc ebx
  .endw

  invoke ShowView, [xsi].hWnd, RV_RESULTS
  invoke ColumnsLayout, addr [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)], 0
  mov ebx, dSort
  dec ebx
  OCall xsi.SortSet, addr [xsi].Lists[LV_RESULTS*sizeof(LIST_VIEW)], ebx, dDown
  .if pTop != NULL
    xor ebx, ebx
    .while TRUE
      invoke ResultItem, [xsi].hResults, ebx
      .break .if xax == NULL || xax == pTop
      inc ebx
    .endw
    .if xax != NULL
      invoke ViewTop, [xsi].hResults, ebx
    .endif
  .endif
  OCall xsi.MoreButton
  OCall xsi.MoreStatus

@@Exit:
  .if pItem != NULL
    MemFree pItem
  .endif
  MemFree pData
MethodEnd
