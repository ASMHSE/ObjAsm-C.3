; ==================================================================================================
; Title:      RadioFirst.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: first start without Radio.ini.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Radio_Stations.ini has the stations that come with the program, but no settings of a
;               user. It is only used if there is no Radio.ini. Then Radio.ini starts as a copy of it, and
;               all settings have their default values.
;             - Radio never writes to Radio_Stations.ini.
;             - If the file is missing or damaged, Radio.ini is not made. So it is enough to put a good
;               Radio_Stations.ini into the folder and to start Radio again.
; ==================================================================================================


.const
CStr szListFile,    "Radio_Stations.ini"

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.FirstStart
; Purpose:    Make Radio.ini if it does not exist. Sets cListFile and dListState.
; Arguments:  None.
; Return:     Nothing.

Method Application.FirstStart, uses xbx xdi xsi
  local pText:PSTRING, dCount:DWORD, cOrder[16]:CHR

  SetObject xsi
  invoke StrCopy, addr [xsi].cListFile, addr [xsi].cIniFile
  invoke GetFileAttributes, addr [xsi].cIniFile
  .if eax != INVALID_FILE_ATTRIBUTES
    ExitMethod                                          ;Not the first start
  .endif
  invoke GetLastError
  .if eax != ERROR_FILE_NOT_FOUND
    ExitMethod                                          ;It may exist, but Windows cannot tell
  .endif

  invoke ViewPath, addr [xsi].cIniFile, offset szListFile, addr [xsi].cListFile
  mov [xsi].dListState, LIST_MISSING
  invoke GetFileAttributes, addr [xsi].cListFile
  .if eax == INVALID_FILE_ATTRIBUTES
    ExitMethod
  .endif

  ;Each line must be a station and the numbers must be complete
  mov [xsi].dListState, LIST_DAMAGED
  m2z dCount
  xor ebx, ebx                                          ;ebx = number of bad lines
  mov pText, $invoke(LoadSection, addr [xsi].cListFile, offset szStations)
  .if xax == NULL
    ExitMethod
  .endif
  mov xdi, xax
  .while CHR ptr [xdi] != 0
    .if CHR ptr [xdi] != ";"
      mov eax, dCount
      inc eax
      invoke EntryValue, xdi, eax
      .if xax != NULL
        invoke StrPos, xax, $OfsCStr("://")
      .endif
      .if xax != NULL
        inc dCount
      .else
        inc ebx
      .endif
    .endif
    invoke StrLength, xdi
    lea xdi, [xdi + sizeof(CHR)*xax + sizeof(CHR)]
  .endw
  MemFree pText
  invoke GetPrivateProfileString, offset szSettings, $OfsCStr("CountryOrder"), $OfsCStr(""), \
                                  addr cOrder, lengthof(cOrder), addr [xsi].cListFile
  .if eax == 0 || ebx != 0 || dCount == 0               ;Without the end or with bad lines
    m2z [xsi].cListFile
    ExitMethod
  .endif

  mov [xsi].dListState, LIST_NOT_COPIED
  OCall xsi.FirstCopy
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.FirstCopy
; Purpose:    Copy Radio_Stations.ini to Radio.ini.
; Arguments:  None.
; Return:     eax = FALSE if failed. Then the stations are read from Radio_Stations.ini.

Method Application.FirstCopy, uses xsi
  SetObject xsi
  invoke CopyFile, addr [xsi].cListFile, addr [xsi].cIniFile, TRUE
  .if eax != FALSE
    invoke SetFileAttributes, addr [xsi].cIniFile, FILE_ATTRIBUTE_NORMAL  ;Not write protected
    invoke StrCopy, addr [xsi].cListFile, addr [xsi].cIniFile
    mov [xsi].dListState, LIST_OK
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.IniReady
; Purpose:    Make sure that Radio.ini exists before a station is written.
; Arguments:  None.
; Return:     eax = FALSE if it does not exist and could not be made.

Method Application.IniReady, uses xbx xsi
  local hFile:HANDLE, dBOM:DWORD, dDone:DWORD

  SetObject xsi
  invoke GetFileAttributes, addr [xsi].cIniFile
  .if eax != INVALID_FILE_ATTRIBUTES
    mov eax, TRUE
  .elseif [xsi].dListState == LIST_NOT_COPIED
    OCall xsi.FirstCopy
  .else
    ;The first two bytes tell Windows to write Unicode. Otherwise it would lose some characters
    xor ebx, ebx
    mov hFile, $invoke(CreateFile, addr [xsi].cIniFile, GENERIC_WRITE, 0, NULL, CREATE_NEW, \
                                   FILE_ATTRIBUTE_NORMAL, 0)
    .if xax != INVALID_HANDLE_VALUE
      mov dBOM, 0FEFFh
      invoke WriteFile, hFile, addr dBOM, 2, addr dDone, NULL
      mov ebx, eax
      invoke CloseHandle, hFile
    .endif
    mov eax, ebx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.OnListProblem
; Purpose:    Event procedure for WM_LIST_PROBLEM: tell the user why there is no list.
; Arguments:  Arg1: First message parameter.
;             Arg2: Second message parameter.
; Return:     eax = Zero.

Method Application.OnListProblem, uses xbx xsi, wParam:WPARAM, lParam:LPARAM
  SetObject xsi
  .if [xsi].dListState == LIST_MISSING
    lea xbx, szListMissing
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Radio_Stations.ini is missing")
  .elseif [xsi].dListState == LIST_DAMAGED
    lea xbx, szListDamaged
    OCall [xsi].Display::RadioDisplay.SetStatus, $OfsCStr("Radio_Stations.ini is damaged")
  .else
    lea xbx, szListNotCopied
  .endif
  invoke AppTrBox, [xsi].hWnd, xbx, $OfsCStr("Radio"), MB_OK or MB_ICONWARNING
  xor eax, eax
MethodEnd

.const
CStr szListMissing,   "The station list is missing.", 13, 10, 13, 10, \
                      "Radio needs the file Radio_Stations.ini in the same folder as Radio.exe. ", \
                      "Close Radio, copy the file there and start Radio again."
CStr szListDamaged,   "The station list is damaged.", 13, 10, 13, 10, \
                      "The file Radio_Stations.ini is not complete or has a wrong entry. ", \
                      "Close Radio, replace the file with the original one and start Radio again."
CStr szListNotCopied, "Radio cannot write to its folder.", 13, 10, 13, 10, \
                      "It works, but the settings and changes to the station list will be lost. ", \
                      "Move the folder of Radio to a place where you can write, like Documents."
.code
