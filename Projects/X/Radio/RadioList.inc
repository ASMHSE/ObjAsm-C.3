; ==================================================================================================
; Title:      RadioList.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio, application object: new addresses for a Radio.ini of an older version.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Radio.ini starts as a copy of Radio_Stations.ini. ListVersion in [Settings] is the version of
;               the list, no entry means 1. If it is older than LIST_VERSION, the addresses of ListFixes are
;               replaced once. Then ListVersion is written, so what the user changes later stays.
;             - An address is only replaced if name and address are exactly the ones that came with the
;               program. The old address is kept in [OldAddress], as after a search, so the user can restore
;               it. A station that has already an old address, or whose old address was restored by the
;               user, stays as it is.
;             - Before the first change, Radio.ini is copied to Radio_before_list_2.ini. Without this
;               copy nothing is changed.
;             - Next version: increase LIST_VERSION, the file name and ListVersion in Radio_Stations.ini, and
;               add the new addresses with their version.
; ==================================================================================================


LIST_VERSION      equ   2

.const
CStr szKeyListVer,  "ListVersion"
CStr szListBackup,  "Radio_before_list_2.ini"

;Name, old address, new address
CStr szFixName1,    "Smooth FM 95.3"
CStr szFixOld1,     "https://playerservices.streamtheworld.com/api/livestream-redirect/SMOOTH953_AAC48.aac"
CStr szFixNew1,     "https://playerservices.streamtheworld.com/api/livestream-redirect/SMOOTH953.mp3"
CStr szFixName2,    "Radio Beat"
CStr szFixOld2,     "https://icecast2.play.cz/beat128aac"
CStr szFixNew2,     "http://icecast2.play.cz/radiobeat128.mp3"
CStr szFixName3,    "DR P1"
CStr szFixOld3,     "http://live-icy.gss.dr.dk/A/A03H.mp3"
CStr szFixNew3,     "https://drliveradio2.akamaized.net/hls/live/2118698/p1/masterab.m3u8"

align 8
ListFixes         POINTER   offset szFixName1, offset szFixOld1, offset szFixNew1, \
                            offset szFixName2, offset szFixOld2, offset szFixNew2, \
                            offset szFixName3, offset szFixOld3, offset szFixNew3
                  POINTER   NULL

.code
; --------------------------------------------------------------------------------------------------
; Method:     Application.ListUpdate
; Purpose:    Replace the addresses of an older list that do not work any more.
; Arguments:  None.
; Return:     Nothing.

Method Application.ListUpdate, uses xbx xdi xsi
  local dIndex:DWORD, dSaved:DWORD, dFailed:DWORD, cOld[MAX_URL_CHARS]:CHR, cPath[MAX_PATH]:CHR

  SetObject xsi
  .if [xsi].dListState != LIST_OK
    ExitMethod                                          ;There is no Radio.ini
  .endif
  invoke GetPrivateProfileInt, offset szSettings, offset szKeyListVer, 1, addr [xsi].cIniFile
  .if eax >= LIST_VERSION
    ExitMethod
  .endif
  m2z dSaved
  m2z dFailed
  m2z dIndex
  .while dFailed == FALSE
    OCall xsi.GetStation, dIndex
    .break .if xax == NULL
    mov xdi, xax
    lea xbx, ListFixes
    .while POINTER ptr [xbx] != NULL
      invoke StrComp, addr [xdi].STATION.cName, POINTER ptr [xbx]
      .if eax == 0
        invoke StrComp, addr [xdi].STATION.cURL, POINTER ptr [xbx + sizeof(POINTER)]
      .endif
      .if eax == 0
        OCall xsi.ReadEntry, offset szNoSearch, dIndex, NULL
        .if eax == FALSE
          OCall xsi.ReadEntry, offset szOldAddr, dIndex, NULL
        .endif
        .if eax == FALSE
          .if dSaved == FALSE                           ;First the copy
            invoke ViewPath, addr [xsi].cIniFile, offset szListBackup, addr cPath
            invoke CopyFile, addr [xsi].cIniFile, addr cPath, TRUE
            .if eax == FALSE
              invoke GetLastError
              .if eax != ERROR_FILE_EXISTS              ;It exists if the last attempt was interrupted
                ExitMethod
              .endif
            .endif
            mov dSaved, TRUE
          .endif
          invoke StrCopy, addr cOld, addr [xdi].STATION.cURL
          OCall xsi.WriteEntry, offset szOldAddr, dIndex, addr cOld
          .if eax != FALSE
            OCall xsi.WriteEntry, offset szStations, dIndex, POINTER ptr [xbx + 2*sizeof(POINTER)]
          .endif
          .if eax == FALSE
            mov dFailed, TRUE                           ;Again at the next start
          .else
            invoke StrCCopy, addr [xdi].STATION.cURL, POINTER ptr [xbx + 2*sizeof(POINTER)], MAX_URL_CHARS - 1
          .endif
        .endif
        .break
      .endif
      add xbx, 3*sizeof(POINTER)
    .endw
    inc dIndex
  .endw
  .if dFailed == FALSE
    OCall xsi.WriteSetting, offset szKeyListVer, LIST_VERSION
  .endif
MethodEnd
