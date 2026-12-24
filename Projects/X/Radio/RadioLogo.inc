; ==================================================================================================
; Title:      RadioLogo.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioLogo object: looks for the address of the logo of a station.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Needs WIDE_STRING.
;             - The directory Radio Browser has an address of a picture for many stations. Only stations
;               that are the same for sure are used: the one with the same address, or a clear match of
;               the name, see FdIsClear. Others with the same name, homepage and country count too.
;             - The begin of each picture is downloaded to check its type and size. Very small ones and
;               types that Google Cast does not show (ICO, SVG) are not used.
;             - The results are kept in Radio_Logos.ini beside Radio.ini, also when there is no logo.
;               Each line: number of the station = day | width | height | address of the logo | name
;             - A worker thread does everything. Nobody waits for it: a logo that comes too late is used
;               the next time.
; ==================================================================================================


LOGO_MAX_TRIES    equ   8                               ;Pictures per station
LOGO_MAX_BYTES    equ   256*1024                        ;Downloaded per picture to find its size
LOGO_MIN_LONG     equ   96                              ;Pixels, long and short side
LOGO_MIN_SHORT    equ   48
LOGO_MAX_SIDE     equ   1280                            ;Google Cast scales larger ones
LOGO_GOOD         equ   512                             ;More is not better
LOGO_DAYS         equ   60                              ;Look again after these days
LOGO_DAYS_NONE    equ   14

LOGO_JOB struct
  cFile           CHR       MAX_PATH dup(?)
  cBest           CHR       MAX_FOUND_URL dup(?)
  dWidth          DWORD     ?
  dHeight         DWORD     ?
  dBest           DWORD     ?                           ;Score
  dTries          DWORD     ?
  dFailed         DWORD     ?                           ;TRUE = a picture could not be checked now
  bData           BYTE      LOGO_MAX_BYTES + 64 dup(?)
  Job             FINDER_JOB <>
LOGO_JOB ends
PLOGO_JOB typedef ptr LOGO_JOB


; --------------------------------------------------------------------------------------------------
; Object:     RadioLogo
; Purpose:    Look for the logo of a station. Cancel, dRequest and dPending are the ones of RadioFinder.

Object RadioLogo,, RadioFinder
  StaticMethod      Find,           PSTRING, PSTRING, PSTRING   ;Name, address, country code
  StaticMethod      GetLogo,        PSTRING, PSTRING, PSTRING, POINTER, POINTER
  StaticMethod      SetFile,        PSTRING                     ;-> Path of Radio.ini

  DefineVariable    cFile,          CHR,        MAX_PATH dup(0)
ObjectEnd


LgSameURL         proto :PSTRING, :PFOUND_STATION

CStr szLgLogos,     "Logos"
CStr szLgHead,      0FEFFh, "; Logos of the stations for the TV. Radio writes this file. It can be deleted.", 13, 10, "[Logos]", 13, 10

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  LgKey
; Purpose:    Return the number of a station: FNV-1a hash of the name and the address.
; Arguments:  Arg1: -> Name.
;             Arg2: -> Address.
;             Arg3: -> Buffer for 12 characters.
; Return:     Nothing.

LgKey proc uses xbx xsi pName:PSTRING, pURL:PSTRING, pKey:PSTRING
  mov eax, 811C9DC5h
  mov xsi, pName
  mov ebx, 2
  .while ebx != 0
    .while CHR ptr [xsi] != 0
      movzx ecx, CHR ptr [xsi]
      xor eax, ecx
      imul eax, eax, 01000193h
      add xsi, sizeof(CHR)
    .endw
    xor eax, "|"
    imul eax, eax, 01000193h
    mov xsi, pURL
    dec ebx
  .endw
  mov ebx, eax
  invoke wsprintf, pKey, $OfsCStr("%08X"), ebx
  ret
LgKey endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgToday
; Purpose:    Return the number of the day.
; Arguments:  None.
; Return:     eax = Days.

LgToday proc
  local Ft:FILETIME

  invoke GetSystemTimeAsFileTime, addr Ft
  mov eax, Ft.dwHighDateTime                            ;Units of 429.5 seconds
  mov ecx, 201                                          ;201.166 per day, enough here
  xor edx, edx
  div ecx
  ret
LgToday endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgSize
; Purpose:    Read the size of a picture. Types: PNG, JPEG, GIF, BMP and WebP.
; Arguments:  Arg1: -> Data, followed by 64 zero BYTEs.
;             Arg2: Number of BYTEs.
;             Arg3: -> DWORD: width.
;             Arg4: -> DWORD: height.
; Return:     eax = TRUE if it is one of these types.

LgSize proc uses xbx xdi xsi pData:POINTER, dBytes:DWORD, pWidth:POINTER, pHeight:POINTER
  mov xsi, pData
  xor ebx, ebx                                          ;ebx = width, edi = height
  xor edi, edi
  mov eax, [xsi]
  .if dBytes < 32
    ;Too short
  .elseif eax == 474E5089h                              ;PNG
    .if DWORD ptr [xsi + 12] == 52444849h               ;IHDR
      mov ebx, [xsi + 16]
      mov edi, [xsi + 20]
      bswap ebx
      bswap edi
    .endif
  .elseif eax == 38464947h                              ;GIF8
    movzx ebx, WORD ptr [xsi + 6]
    movzx edi, WORD ptr [xsi + 8]
  .elseif ax == 4D42h                                   ;BM
    mov ebx, [xsi + 18]
    mov edi, [xsi + 22]
    .if SDWORD ptr edi < 0
      neg edi
    .endif
  .elseif eax == 46464952h && DWORD ptr [xsi + 8] == 50424557h  ;RIFF, WEBP
    mov eax, [xsi + 12]
    .if eax == 58385056h                                ;VP8X
      mov ebx, [xsi + 24]
      and ebx, 0FFFFFFh
      inc ebx
      mov edi, [xsi + 27]
      and edi, 0FFFFFFh
      inc edi
    .elseif eax == 20385056h                            ;VP8
      movzx ebx, WORD ptr [xsi + 26]
      and ebx, 3FFFh
      movzx edi, WORD ptr [xsi + 28]
      and edi, 3FFFh
    .elseif eax == 4C385056h                            ;VP8L
      mov ebx, [xsi + 21]
      mov edi, ebx
      and ebx, 3FFFh
      inc ebx
      shr edi, 14
      and edi, 3FFFh
      inc edi
    .endif
  .elseif ax == 0D8FFh                                  ;JPEG: look for the frame header
    mov ecx, 2
    .while ecx < dBytes
      .if BYTE ptr [xsi + xcx] != 0FFh
        inc ecx
        .continue
      .endif
      movzx eax, BYTE ptr [xsi + xcx + 1]
      .if eax == 0FFh                                   ;Fill BYTE
        inc ecx
        .continue
      .endif
      .if eax >= 0C0h && eax <= 0CFh && eax != 0C4h && eax != 0C8h && eax != 0CCh
        movzx edi, WORD ptr [xsi + xcx + 5]
        movzx ebx, WORD ptr [xsi + xcx + 7]
        rol di, 8
        rol bx, 8
        .break
      .endif
      .if eax == 1 || (eax >= 0D0h && eax <= 0D8h)      ;Without length
        add ecx, 2
      .elseif eax == 0D9h || eax == 0DAh || eax == 0    ;Too late
        .break
      .else
        movzx eax, WORD ptr [xsi + xcx + 2]
        rol ax, 8
        lea ecx, [ecx + eax + 2]
      .endif
    .endw
  .endif
  mov xax, pWidth
  mov [xax], ebx
  mov xax, pHeight
  mov [xax], edi
  xor eax, eax
  .if ebx != 0 && edi != 0
    inc eax
  .endif
  ret
LgSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgIsPublic
; Purpose:    Check the host: only names in the Internet, no addresses of the own network.
; Arguments:  Arg1: -> Host.
; Return:     eax = TRUE or FALSE.

LgIsPublic proc uses xbx pHost:PSTRING
  invoke StrRScan, pHost, "."
  .if xax != NULL
    lea xbx, [xax + sizeof(CHR)]
    movzx ecx, CHR ptr [xbx]
    or ecx, 20h
    .if ecx >= "a" && ecx <= "z"
      invoke StrIComp, xbx, $OfsCStr("local")
      .if eax != 0
        invoke StrIComp, xbx, $OfsCStr("lan")
        .if eax != 0
          mov eax, TRUE
          ret
        .endif
      .endif
    .endif
  .endif
  xor eax, eax
  ret
LgIsPublic endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgDownload
; Purpose:    Download the begin of a picture.
; Arguments:  Arg1: -> LOGO_JOB.
;             Arg2: -> Address.
; Return:     eax = Number of BYTEs, 0 = failed.
; Note:       dFailed is set if the server could not be reached. A missing file is a clear answer.

LgDownload proc uses xbx xdi xsi pJob:PLOGO_JOB, pURL:PSTRING
  local Parts:CAST_URL, cHost[256]:CHR, dStatus:DWORD, dSize:DWORD, dRead:DWORD, dSecure:DWORD, dStart:DWORD
  local hSession:HINTERNET, hConnect:HINTERNET, hRequest:HINTERNET

  mov xsi, pJob
  invoke MemZero, addr [xsi].LOGO_JOB.bData, sizeof(LOGO_JOB.bData)
  xor edi, edi                                          ;edi = BYTEs
  xor eax, eax
  mov hConnect, xax
  mov hRequest, xax
  invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0
  .if xax == NULL                                       ;Before Windows 8.1
    invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0
  .endif
  mov hSession, xax
  .if xax == NULL
    xor eax, eax
    ret
  .endif
  invoke WinHttpSetTimeouts, hSession, 5000, 5000, 5000, 6000
  invoke MemZero, addr Parts, sizeof(Parts)
  mov Parts.dwStructSize, sizeof(Parts)
  lea xax, cHost
  mov Parts.lpszHostName, xax
  mov Parts.dwHostNameLength, lengthof(cHost)
  mov Parts.dwUrlPathLength, -1
  mov Parts.dwExtraInfoLength, -1
  invoke WinHttpCrackUrl, pURL, 0, 0, addr Parts
  .if eax == FALSE
    jmp @@Exit
  .endif
  invoke LgIsPublic, addr cHost
  .if eax == FALSE
    jmp @@Exit
  .endif
  movzx ebx, Parts.nPort
  invoke WinHttpConnect, hSession, addr cHost, bx, 0
  mov hConnect, xax
  .if xax == NULL
    jmp @@Failed
  .endif
  m2z dSecure
  .if Parts.nScheme == INTERNET_SCHEME_HTTPS
    mov dSecure, WINHTTP_FLAG_SECURE
  .endif
  mov xbx, Parts.lpszUrlPath
  .if xbx == NULL
    lea xbx, $OfsCStr("/")
  .endif
  invoke WinHttpOpenRequest, hConnect, $OfsCStr("GET"), xbx, NULL, NULL, NULL, dSecure
  mov hRequest, xax
  .if xax == NULL
    jmp @@Failed
  .endif
  mov dStatus, 2                                        ;High: never log on with the Windows account
  invoke WinHttpSetOption, hRequest, 77, addr dStatus, sizeof(DWORD)  ;WINHTTP_OPTION_AUTOLOGON_POLICY
  invoke WinHttpSendRequest, hRequest, NULL, 0, NULL, 0, 0, 0
  .if eax != FALSE
    invoke WinHttpReceiveResponse, hRequest, NULL
  .endif
  .if eax == FALSE
    jmp @@Failed
  .endif
  m2z dStatus
  mov dSize, sizeof(DWORD)
  invoke WinHttpQueryHeaders, hRequest, WINHTTP_QUERY_STATUS_CODE or WINHTTP_QUERY_FLAG_NUMBER, \
                              NULL, addr dStatus, addr dSize, NULL
  .if dStatus >= 500
    jmp @@Failed
  .elseif dStatus != 200
    jmp @@Exit
  .endif
  mov dStart, $32($invoke(GetTickCount))
  .while edi < LOGO_MAX_BYTES
    mov eax, LOGO_MAX_BYTES
    sub eax, edi
    mov dSize, eax
    invoke WinHttpReadData, hRequest, addr [xsi].LOGO_JOB.bData[xdi], dSize, addr dRead
    .break .if eax == FALSE || dRead == 0
    add edi, dRead
    .break .if edi >= 65536                             ;The size is nearly always at the begin
    invoke GetTickCount
    sub eax, dStart
    .break .if eax > 8000
  .endw
  jmp @@Exit

@@Failed:
  mov [xsi].LOGO_JOB.dFailed, TRUE
@@Exit:
  .if hRequest != NULL
    invoke WinHttpCloseHandle, hRequest
  .endif
  .if hConnect != NULL
    invoke WinHttpCloseHandle, hConnect
  .endif
  invoke WinHttpCloseHandle, hSession
  mov eax, edi
  ret
LgDownload endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgCheck
; Purpose:    Check a picture and keep it if it is the best until now.
; Arguments:  Arg1: -> LOGO_JOB.
;             Arg2: -> Address.
; Return:     Nothing.

LgCheck proc uses xbx xdi xsi pJob:PLOGO_JOB, pURL:PSTRING
  local dWidth:DWORD, dHeight:DWORD, dBytes:DWORD

  mov xsi, pJob
  inc [xsi].LOGO_JOB.dTries
  invoke LgDownload, xsi, pURL
  mov dBytes, eax
  invoke LgSize, addr [xsi].LOGO_JOB.bData, dBytes, addr dWidth, addr dHeight
  .if eax != FALSE
    mov ebx, dWidth                                     ;ebx = long side, edi = short side
    mov edi, dHeight
    .if ebx < edi
      xchg ebx, edi
    .endif
    .if ebx >= LOGO_MIN_LONG && ebx <= LOGO_MAX_SIDE && edi >= LOGO_MIN_SHORT
      .if edi > LOGO_GOOD
        mov edi, LOGO_GOOD
      .endif
      .if edi > [xsi].LOGO_JOB.dBest
        mov [xsi].LOGO_JOB.dBest, edi
        m2m [xsi].LOGO_JOB.dWidth, dWidth, eax
        m2m [xsi].LOGO_JOB.dHeight, dHeight, eax
        invoke StrCCopy, addr [xsi].LOGO_JOB.cBest, pURL, MAX_FOUND_URL - 1
      .endif
    .endif
  .endif
  ret
LgCheck endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgSearch
; Purpose:    Do the whole job.
; Arguments:  Arg1: -> LOGO_JOB.
; Return:     eax = TRUE if the result is final, also if there is no logo.

LgSearch proc uses xbx xdi xsi pJob:PLOGO_JOB
  local pAnchor:PFOUND_STATION, pOther:PFOUND_STATION, dUse:DWORD, dSame:DWORD, dOther:DWORD

  mov xbx, pJob
  lea xsi, [xbx].LOGO_JOB.Job
  assume xsi:PFINDER_JOB
  invoke FdNormalize, addr [xsi].cName, addr [xsi].cKey
  .if [xsi].cKey == 0
    mov eax, TRUE
    ret
  .endif
  invoke FdServers, xsi
  invoke FdQuery, xsi, addr [xsi].cName, TRUE
  .if eax == FALSE
    ret
  .endif
  invoke FdQuery, xsi, addr [xsi].cName, FALSE
  .if eax == FALSE
    ret
  .endif

  ;Which one is it?
  m2z pAnchor
  xor ebx, ebx
  lea xdi, [xsi].Stations
  .while ebx < [xsi].dCount
    invoke LgSameURL, addr [xsi].cOldURL, xdi
    .if eax != FALSE
      mov pAnchor, xdi
      .break
    .endif
    add xdi, sizeof(FOUND_STATION)
    inc ebx
  .endw
  .if pAnchor == NULL
    invoke FdIsClear, xsi
    .if eax != FALSE
      xor ebx, ebx
      lea xdi, [xsi].Stations
      .while ebx < [xsi].dCount
        .ifBitSet [xdi].FOUND_STATION.dFlags, FSF_EXACT
          mov pAnchor, xdi
          .break
        .endif
        add xdi, sizeof(FOUND_STATION)
        inc ebx
      .endw
    .endif
  .endif
  .if pAnchor == NULL
    mov eax, TRUE
    ret
  .endif

  xor ebx, ebx
  lea xdi, [xsi].Stations
  .while ebx < [xsi].dCount
    m2z dUse
    invoke LgSameURL, addr [xsi].cOldURL, xdi
    .if eax != FALSE || xdi == pAnchor
      mov dUse, TRUE
    .else
      mov xcx, pAnchor
      .ifBitSet [xdi].FOUND_STATION.dFlags, FSF_EXACT
        .if [xcx].FOUND_STATION.cHome != 0
          invoke StrComp, addr [xcx].FOUND_STATION.cHome, addr [xdi].FOUND_STATION.cHome
          .if eax == 0
            mov xcx, pAnchor
            invoke StrComp, addr [xcx].FOUND_STATION.cCountry, addr [xdi].FOUND_STATION.cCountry
            .if eax == 0
              mov dUse, TRUE
            .endif
          .endif
        .endif
      .endif
    .endif
    .if dUse != FALSE
      invoke FdIsURL, addr [xdi].FOUND_STATION.cIcon
      .if eax == FALSE
        m2z dUse
      .endif
    .endif
    .if dUse != FALSE                                   ;The same picture only once
      lea xax, [xsi].Stations
      mov pOther, xax
      .while TRUE
        mov xcx, pOther
        .break .if xcx == xdi
        invoke StrComp, addr [xcx].FOUND_STATION.cIcon, addr [xdi].FOUND_STATION.cIcon
        .if eax == 0
          m2z dUse
          .break
        .endif
        add pOther, sizeof(FOUND_STATION)
      .endw
    .endif
    .if dUse != FALSE
      invoke FdIsLive, xsi
      .if eax == FALSE
        ret
      .endif
      invoke LgCheck, pJob, addr [xdi].FOUND_STATION.cIcon
      mov xcx, pJob
      .break .if [xcx].LOGO_JOB.dTries >= LOGO_MAX_TRIES || [xcx].LOGO_JOB.dBest >= 256
    .endif
    add xdi, sizeof(FOUND_STATION)
    inc ebx
  .endw
  assume xsi:NOTHING
  mov xcx, pJob
  mov eax, TRUE
  .if [xcx].LOGO_JOB.dBest == 0 && [xcx].LOGO_JOB.dFailed != FALSE
    xor eax, eax                                        ;Try again the next time
  .endif
  ret
LgSearch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgSameURL
; Purpose:    Check if a station of the directory has this address.
; Arguments:  Arg1: -> Address.
;             Arg2: -> FOUND_STATION.
; Return:     eax = TRUE or FALSE.

LgSameURL proc uses xbx pURL:PSTRING, pStation:PFOUND_STATION
  mov xbx, pStation
  invoke StrComp, addr [xbx].FOUND_STATION.cURL, pURL
  .if eax != 0
    invoke StrComp, addr [xbx].FOUND_STATION.cResolved, pURL
  .endif
  .if eax == 0
    inc eax
  .else
    xor eax, eax
  .endif
  ret
LgSameURL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgStore
; Purpose:    Write the result.
; Arguments:  Arg1: -> LOGO_JOB.
; Return:     Nothing.

LgStore proc uses xbx xsi pJob:PLOGO_JOB
  local cKey[12]:CHR, cText[MAX_FOUND_URL + MAX_NAME_CHARS + 64]:CHR, hFile:HANDLE, dDone:DWORD, dDay:DWORD

  mov xsi, pJob
  assume xsi:PLOGO_JOB
  invoke CreateFile, addr [xsi].cFile, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, 0
  .if xax != INVALID_HANDLE_VALUE                       ;A new file must be Unicode
    mov hFile, xax
    invoke StrLength, offset szLgHead
    lea ebx, [eax*sizeof(CHR)]
    invoke WriteFile, hFile, offset szLgHead, ebx, addr dDone, NULL
    invoke CloseHandle, hFile
  .endif
  invoke LgKey, addr [xsi].Job.cName, addr [xsi].Job.cOldURL, addr cKey
  mov dDay, $32($invoke(LgToday))
  invoke wsprintf, addr cText, $OfsCStr("%u|%u|%u|"), dDay, [xsi].dWidth, [xsi].dHeight
  invoke StrCat, addr cText, addr [xsi].cBest           ;wsprintf is limited to 1024 characters
  invoke StrCat, addr cText, $OfsCStr("|")
  invoke StrCat, addr cText, addr [xsi].Job.cName
  invoke WritePrivateProfileString, offset szLgLogos, addr cKey, addr cText, addr [xsi].cFile
  assume xsi:NOTHING
  ret
LgStore endp

; --------------------------------------------------------------------------------------------------
; Procedure:  LgWorker
; Purpose:    Worker thread.
; Arguments:  Arg1: -> LOGO_JOB. It is released.
; Return:     eax = 0.

LgWorker proc uses xbx xsi pJob:PLOGO_JOB
  mov xsi, pJob
  mov xbx, [xsi].LOGO_JOB.Job.pFinder
  invoke LgSearch, xsi
  .if eax != FALSE
    invoke LgStore, xsi
  .endif
  MemFree xsi
  lock dec [xbx].$Obj(RadioLogo).dPending               ;Last access to the object
  xor eax, eax
  ret
LgWorker endp


; ==================================================================================================
;    RadioLogo implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioLogo.Find
; Purpose:    Look for a logo in the background, if it is not known or old. An other search is canceled.
; Arguments:  Arg1: -> Name of the station.
;             Arg2: -> Address of the station.
;             Arg3: -> Country code, may be empty.
; Return:     Nothing.

Method RadioLogo.Find, uses xbx xsi, pName:PSTRING, pURL:PSTRING, pCountry:PSTRING
  SetObject xsi
  OCall xsi.Cancel
  OCall xsi.GetLogo, pName, pURL, NULL, NULL, NULL
  .if eax != -1                                         ;Known
    ExitMethod
  .endif
  invoke FdIsURL, pURL
  .if eax == FALSE
    ExitMethod
  .endif
  MemAlloc sizeof(LOGO_JOB), MEM_INIT_ZERO
  .if xax != NULL
    mov xbx, xax
    assume xbx:PLOGO_JOB
    invoke StrCCopy, addr [xbx].cFile, addr [xsi].cFile, MAX_PATH - 1
    mov [xbx].Job.pFinder, xsi
    m2m [xbx].Job.dRequest, [xsi].dRequest, eax
    mov [xbx].Job.dMax, FINDER_MAX_FOUND
    invoke StrCCopy, addr [xbx].Job.cName, pName, MAX_NAME_CHARS - 1
    invoke StrCCopy, addr [xbx].Job.cOldURL, pURL, MAX_URL_CHARS - 1
    invoke StrCCopy, addr [xbx].Job.cCountry, pCountry, 3
    assume xbx:NOTHING
    lock inc [xsi].dPending
    invoke CreateThread, NULL, 0, offset LgWorker, xbx, 0, NULL
    .if xax == 0
      lock dec [xsi].dPending
      MemFree xbx
    .else
      invoke CloseHandle, xax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioLogo.GetLogo
; Purpose:    Return what is known about the logo of a station.
; Arguments:  Arg1: -> Name of the station.
;             Arg2: -> Address of the station.
;             Arg3: -> Buffer for MAX_FOUND_URL characters or NULL.
;             Arg4: -> DWORD: width, or NULL.
;             Arg5: -> DWORD: height, or NULL.
; Return:     eax = TRUE: there is a logo, FALSE: there is none, -1: look for it. The buffer may have
;             an old one also in this case.

Method RadioLogo.GetLogo, uses xbx xdi xsi, pName:PSTRING, pURL:PSTRING, pBuffer:PSTRING, pWidth:POINTER, \
                          pHeight:POINTER
  local cKey[12]:CHR, cText[MAX_FOUND_URL + MAX_NAME_CHARS + 64]:CHR, dNumber[3]:DWORD, pLogo:PSTRING

  SetObject xsi
  .if pBuffer != NULL
    mov xcx, pBuffer
    m2z CHR ptr [xcx]
  .endif
  invoke LgKey, pName, pURL, addr cKey
  invoke GetPrivateProfileString, offset szLgLogos, addr cKey, $OfsCStr(""), addr cText, lengthof(cText), \
                                  addr [xsi].cFile
  xor ebx, ebx
  lea xdi, cText
  .while ebx < 3                                        ;Day, width, height
    invoke FdJsonNumber, xdi
    mov dNumber[xbx*sizeof(DWORD)], eax
    invoke StrLScan, xdi, "|"
    .if xax == NULL
      mov eax, -1
      ExitMethod
    .endif
    lea xdi, [xax + sizeof(CHR)]
    inc ebx
  .endw
  mov pLogo, xdi
  invoke StrLScan, xdi, "|"
  .if xax == NULL
    mov eax, -1
    ExitMethod
  .endif
  m2z CHR ptr [xax]
  add xax, sizeof(CHR)
  invoke StrComp, xax, pName                            ;An other station with the same number
  .if eax != 0
    mov eax, -1
    ExitMethod
  .endif
  xor ebx, ebx                                          ;ebx = there is a logo
  invoke FdIsURL, pLogo                                 ;The file may have been edited
  .if eax != FALSE && dNumber[4] != 0 && dNumber[8] != 0
    inc ebx
    .if pBuffer != NULL
      invoke StrCCopy, pBuffer, pLogo, MAX_FOUND_URL - 1
      mov xcx, pWidth
      m2m DWORD ptr [xcx], dNumber[4], eax
      mov xcx, pHeight
      m2m DWORD ptr [xcx], dNumber[8], eax
    .endif
  .endif
  invoke LgToday
  sub eax, dNumber[0]
  mov ecx, LOGO_DAYS_NONE
  .if ebx != FALSE
    mov ecx, LOGO_DAYS
  .endif
  .if eax > ecx                                         ;Unsigned: also if the clock was wrong
    mov ebx, -1
  .endif
  mov eax, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioLogo.SetFile
; Purpose:    Set the file of the results.
; Arguments:  Arg1: -> Path of Radio.ini.
; Return:     Nothing.

Method RadioLogo.SetFile, uses xsi, pIniFile:PSTRING
  SetObject xsi
  invoke StrCCopy, addr [xsi].cFile, pIniFile, MAX_PATH - 16
  invoke StrRScan, addr [xsi].cFile, "\"
  .if xax != NULL
    m2z CHR ptr [xax + sizeof(CHR)]
  .endif
  invoke StrCat, addr [xsi].cFile, $OfsCStr("Radio_Logos.ini")
MethodEnd
