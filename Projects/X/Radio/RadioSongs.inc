; ==================================================================================================
; Title:      RadioSongs.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm RadioSongs object: reads the titles of a station while a TV plays it.
; Notes:      Version C.1.0, December 2026
;               - Initial release. Needs WIDE_STRING.
;             - The TV fetches the station by itself, so Radio does not receive the titles. This object
;               opens a second connection to the station, reads the titles between the sound (ICY
;               metadata) and discards the sound. Nothing is decoded and no sound device is used.
;             - Costs: a second listener at the station and its data, 58 MB per hour with 128 kbit/s.
;             - A station without titles is not asked again until Radio ends. HLS stations have no such
;               titles.
;             - After a failure the worker waits longer each time, then it gives up.
;             - The worker thread owns its data together with the object. It only posts WM_SONG_NEWS.
; ==================================================================================================


SONG_MAX_META     equ   255*16                          ;BYTEs of a title block, limit of the protocol
SONG_MAX_INTERVAL equ   1024*1024                       ;BYTEs of sound between two title blocks
SONG_GOOD_TIME    equ   60000                           ;ms: such a connection was a good one
SONG_TRIES        equ   4                               ;Attempts after a failure
SONG_SKIPS        equ   128                             ;Stations not to be asked again
SONG_RETRY_1      equ   5000                            ;ms: wait after a failure
SONG_RETRY_2      equ   30000
SONG_RETRY_3      equ   120000
SONG_RETRY_4      equ   600000
SONG_EXIT_WAIT    equ   1500                            ;ms

;SONG_NEWS.dKind
SN_TITLE          equ   0                               ;New title, empty = none
SN_LOST           equ   1                               ;No connection: the title is not valid any more
SN_NONE           equ   2                               ;The station has no titles, the worker has ended

SONG_NEWS struct
  dRequest        DWORD     ?
  dKind           DWORD     ?
  cText           CHR       MAX_TITLE_CHARS dup(?)
  cStation        CHR       MAX_NAME_CHARS dup(?)       ;Name sent by the station, may be empty
SONG_NEWS ends
PSONG_NEWS typedef ptr SONG_NEWS

SONG_JOB struct
  dRefs           DWORD     ?                           ;The object and the thread
  dQuit           DWORD     ?
  dRequest        DWORD     ?
  hNotify         HWND      ?
  dHasLast        DWORD     ?
  cURL            CHR       MAX_URL_CHARS dup(?)
  cStation        CHR       MAX_NAME_CHARS dup(?)
  cLast           CHR       MAX_TITLE_CHARS dup(?)      ;Last title posted
  bData           BYTE      SONG_MAX_META + 16 dup(?)
SONG_JOB ends
PSONG_JOB typedef ptr SONG_JOB

Object RadioSongs,, Primer
  RedefineMethod    Done
  RedefineMethod    Init,           POINTER, HWND               ;-> Owner, notification window
  StaticMethod      IsRefused,      PSTRING                     ;-> Address
  StaticMethod      Refuse,         PSTRING                     ;-> Address
  StaticMethod      Start,          PSTRING                     ;-> Address
  StaticMethod      Stop

  DefineVariable    hNotify,        HWND,       0
  DefineVariable    pJob,           PSONG_JOB,  NULL            ;NULL = stopped
  DefineVariable    hThread,        HANDLE,     0
  DefineVariable    dRequest,       DWORD,      0
  DefineVariable    dStartTick,     DWORD,      0
  DefineVariable    dSkips,         DWORD,      0               ;Number of entries written to dSkip
  DefineVariable    dSkip,          DWORD,      SONG_SKIPS dup(0)
ObjectEnd

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  SgHash
; Purpose:    Return a number for an address (FNV-1a).
; Arguments:  Arg1: -> Address.
; Return:     eax = Number.

SgHash proc pText:PSTRING
  mov xdx, pText
  mov eax, 811C9DC5h
  .while CHR ptr [xdx] != 0
    movzx ecx, CHR ptr [xdx]
    xor eax, ecx
    imul eax, eax, 01000193h
    add xdx, sizeof(CHR)
  .endw
  ret
SgHash endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SgRelease
; Purpose:    Release a job. The last owner frees it.
; Arguments:  Arg1: -> SONG_JOB.
; Return:     Nothing.

SgRelease proc uses xsi pJob:PSONG_JOB
  mov xsi, pJob
  mov eax, -1
  lock xadd [xsi].SONG_JOB.dRefs, eax
  .if eax == 1
    MemFree xsi
  .endif
  ret
SgRelease endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SgNews
; Purpose:    Tell the window something.
; Arguments:  Arg1: -> SONG_JOB.
;             Arg2: SN_xxx.
;             Arg3: -> Title or NULL.
; Return:     Nothing.

SgNews proc uses xbx xsi pJob:PSONG_JOB, dKind:DWORD, pText:PSTRING
  mov xsi, pJob
  .if [xsi].SONG_JOB.dQuit == FALSE
    MemAlloc sizeof(SONG_NEWS), MEM_INIT_ZERO
    mov xbx, xax
    .if xbx != NULL
      m2m [xbx].SONG_NEWS.dRequest, [xsi].SONG_JOB.dRequest, eax
      m2m [xbx].SONG_NEWS.dKind, dKind, eax
      .if pText != NULL
        invoke StrCCopy, addr [xbx].SONG_NEWS.cText, pText, MAX_TITLE_CHARS - 1
      .endif
      invoke StrCCopy, addr [xbx].SONG_NEWS.cStation, addr [xsi].SONG_JOB.cStation, MAX_NAME_CHARS - 1
      invoke PostMessage, [xsi].SONG_JOB.hNotify, WM_SONG_NEWS, 0, xbx
      .if eax == 0
        MemFree xbx
      .endif
    .endif
  .endif
  ret
SgNews endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SgRead
; Purpose:    Read an exact number of BYTEs.
; Arguments:  Arg1: -> SONG_JOB. Its bData receives the data.
;             Arg2: HANDLE of the request.
;             Arg3: Number of BYTEs.
;             Arg4: TRUE = keep them (up to SONG_MAX_META), FALSE = discard them.
; Return:     eax = TRUE, FALSE = connection lost or cancelled.

SgRead proc uses xbx xdi xsi pJob:PSONG_JOB, hRequest:HINTERNET, dBytes:DWORD, dKeep:DWORD
  local dRead:DWORD, dSize:DWORD

  mov xsi, pJob
  xor edi, edi                                          ;edi = position in bData
  mov ebx, dBytes                                       ;ebx = BYTEs left
  .while ebx != 0
    mov ecx, ebx
    .if ecx > SONG_MAX_META
      mov ecx, SONG_MAX_META
    .endif
    mov dSize, ecx
    m2z dRead
    invoke WinHttpReadData, hRequest, addr [xsi].SONG_JOB.bData[xdi], dSize, addr dRead
    .if eax == FALSE || dRead == 0 || [xsi].SONG_JOB.dQuit != FALSE
      xor eax, eax
      ret
    .endif
    sub ebx, dRead
    .if dKeep != FALSE
      add edi, dRead
    .endif
  .endw
  mov eax, TRUE
  ret
SgRead endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SgTitle
; Purpose:    Get the title out of a title block and post it if it is a new one.
; Arguments:  Arg1: -> SONG_JOB with bData, zero terminated.
; Return:     Nothing.

SgTitle proc uses xbx xsi pJob:PSONG_JOB
  local dBytes:DWORD, cText[MAX_TITLE_CHARS]:CHR

  mov xsi, pJob
  assume xsi:PSONG_JOB
  m2z cText[0]
  invoke StrPosA, addr [xsi].bData, offset szTagStreamTitle
  .if xax == NULL                                       ;Something else, for example StreamUrl
    ret
  .endif
  lea xbx, [xax + sizeof(szTagStreamTitle) - 1]
  invoke StrPosA, xbx, offset szTagTitleEnd
  .if xax != NULL && xax != xbx                         ;Otherwise an empty title
    sub xax, xbx
    mov dBytes, eax
    invoke TagToText, xbx, dBytes, addr cText, lengthof(cText)
  .endif
  invoke StrComp, addr cText, addr [xsi].cLast
  .if eax != 0 || [xsi].dHasLast == FALSE
    mov [xsi].dHasLast, TRUE
    invoke StrCopy, addr [xsi].cLast, addr cText
    invoke SgNews, xsi, SN_TITLE, addr cText
  .endif
  assume xsi:NOTHING
  ret
SgTitle endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SgListen
; Purpose:    Connect to the station and read its titles until the connection ends.
; Arguments:  Arg1: -> SONG_JOB.
; Return:     eax = FALSE: no connection or lost, TRUE: the station has no titles.

SgListen proc uses xbx xdi xsi pJob:PSONG_JOB
  local Parts:CAST_URL, cHost[256]:CHR, dSize:DWORD, dValue:DWORD, dSecure:DWORD
  local hSession:HINTERNET, hConnect:HINTERNET, hRequest:HINTERNET

  mov xsi, pJob
  assume xsi:PSONG_JOB
  xor eax, eax
  mov hConnect, xax
  mov hRequest, xax
  xor edi, edi                                          ;edi = result
  invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0
  .if xax == NULL
    invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0
  .endif
  mov hSession, xax
  .if xax == NULL
    ret
  .endif
  invoke WinHttpSetTimeouts, hSession, 6000, 6000, 6000, 15000
  invoke MemZero, addr Parts, sizeof(Parts)
  mov Parts.dwStructSize, sizeof(Parts)
  lea xax, cHost
  mov Parts.lpszHostName, xax
  mov Parts.dwHostNameLength, lengthof(cHost)
  mov Parts.dwUrlPathLength, -1
  mov Parts.dwExtraInfoLength, -1
  invoke WinHttpCrackUrl, addr [xsi].cURL, 0, 0, addr Parts
  .if eax == FALSE
    mov edi, TRUE
    jmp @@Exit
  .endif
  movzx ebx, Parts.nPort
  invoke WinHttpConnect, hSession, addr cHost, bx, 0
  mov hConnect, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  m2z dSecure
  .if Parts.nScheme == INTERNET_SCHEME_HTTPS
    mov dSecure, WINHTTP_FLAG_SECURE
  .endif
  mov xbx, Parts.lpszUrlPath                            ;-> Path and all that follows
  .if xbx == NULL
    lea xbx, $OfsCStr("/")
  .endif
  invoke WinHttpOpenRequest, hConnect, $OfsCStr("GET"), xbx, NULL, NULL, NULL, dSecure
  mov hRequest, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  mov dValue, 2                                         ;Some stations redirect from https to http
  invoke WinHttpSetOption, hRequest, 88, addr dValue, sizeof(DWORD)  ;WINHTTP_OPTION_REDIRECT_POLICY
  invoke WinHttpSendRequest, hRequest, $OfsCStr("Icy-MetaData: 1"), -1, NULL, 0, 0, 0
  .if eax != FALSE
    invoke WinHttpReceiveResponse, hRequest, NULL
  .endif
  .if eax == FALSE || [xsi].dQuit != FALSE
    jmp @@Exit
  .endif
  m2z dValue
  mov dSize, sizeof(DWORD)
  invoke WinHttpQueryHeaders, hRequest, WINHTTP_QUERY_STATUS_CODE or WINHTTP_QUERY_FLAG_NUMBER, \
                              NULL, addr dValue, addr dSize, NULL
  .if dValue < 200 || dValue > 299
    .if dValue >= 400 && dValue < 500                   ;Refused: do not insist
      mov edi, TRUE
    .endif
    jmp @@Exit
  .endif
  m2z dValue
  mov dSize, sizeof(DWORD)
  invoke WinHttpQueryHeaders, hRequest, 65535 or WINHTTP_QUERY_FLAG_NUMBER, $OfsCStr("icy-metaint"), \
                              addr dValue, addr dSize, NULL     ;WINHTTP_QUERY_CUSTOM
  .if eax == FALSE || dValue == 0 || dValue > SONG_MAX_INTERVAL
    mov edi, TRUE                                       ;No titles
    jmp @@Exit
  .endif
  mov dSize, sizeof(SONG_JOB.cStation) - sizeof(CHR)
  invoke WinHttpQueryHeaders, hRequest, 65535, $OfsCStr("icy-name"), addr [xsi].cStation, addr dSize, NULL
  .if eax == FALSE
    m2z [xsi].cStation[0]
  .endif

  .while TRUE
    invoke SgRead, xsi, hRequest, dValue, FALSE         ;Sound
    .break .if eax == FALSE
    invoke SgRead, xsi, hRequest, 1, TRUE               ;Size of the title block, 0 = same title
    .break .if eax == FALSE
    movzx ebx, [xsi].bData[0]
    shl ebx, 4
    .if ebx != 0
      invoke SgRead, xsi, hRequest, ebx, TRUE
      .break .if eax == FALSE
      mov [xsi].bData[xbx], 0
      invoke SgTitle, xsi
    .endif
  .endw

@@Exit:
  .if hRequest != NULL
    invoke WinHttpCloseHandle, hRequest
  .endif
  .if hConnect != NULL
    invoke WinHttpCloseHandle, hConnect
  .endif
  invoke WinHttpCloseHandle, hSession
  assume xsi:NOTHING
  mov eax, edi
  ret
SgListen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  SgThread
; Purpose:    Worker thread of RadioSongs.Start.
; Arguments:  Arg1: -> SONG_JOB.
; Return:     eax = 0.

SgThread proc uses xbx xdi xsi pJob:PSONG_JOB
  local dStart:DWORD

  mov xsi, pJob
  xor ebx, ebx                                          ;ebx = failures
  .while [xsi].SONG_JOB.dQuit == FALSE
    mov dStart, $32($invoke(GetTickCount))
    invoke SgListen, xsi
    .if eax != FALSE
      invoke SgNews, xsi, SN_NONE, NULL
      .break
    .endif
    invoke GetTickCount
    sub eax, dStart
    .if eax > SONG_GOOD_TIME
      xor ebx, ebx
    .endif
    inc ebx
    .if ebx >= 2                                        ;A short interruption does not matter
      m2z [xsi].SONG_JOB.dHasLast
      invoke SgNews, xsi, SN_LOST, NULL
    .endif
    .break .if ebx > SONG_TRIES
    mov edi, SONG_RETRY_1                               ;5 s, 30 s, 2 min, 10 min
    .if ebx == 2
      mov edi, SONG_RETRY_2
    .elseif ebx == 3
      mov edi, SONG_RETRY_3
    .elseif ebx > 3
      mov edi, SONG_RETRY_4
    .endif
    mov dStart, $32($invoke(GetTickCount))
    .while [xsi].SONG_JOB.dQuit == FALSE
      invoke Sleep, 200
      invoke GetTickCount
      sub eax, dStart
      .break .if eax >= edi
    .endw
  .endw
  invoke SgRelease, xsi
  xor eax, eax
  ret
SgThread endp

; ==================================================================================================
;    RadioSongs implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     RadioSongs.Done
; Purpose:    Finalize the object. Wait a moment for the end of the thread.
; Arguments:  None.
; Return:     Nothing.

Method RadioSongs.Done, uses xsi
  SetObject xsi
  OCall xsi.Stop
  .if [xsi].hThread != 0
    invoke WaitForSingleObject, [xsi].hThread, SONG_EXIT_WAIT
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSongs.Init
; Purpose:    Initialize the object.
; Arguments:  Arg1: -> Owner object.
;             Arg2: Window that receives WM_SONG_NEWS.
; Return:     Nothing.

Method RadioSongs.Init, uses xsi, pOwner:POINTER, hNotifyWnd:HWND
  SetObject xsi
  ACall xsi.Init, pOwner
  m2m [xsi].hNotify, hNotifyWnd, xax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSongs.IsRefused
; Purpose:    Check if a station shall not be asked for titles.
; Arguments:  Arg1: -> Address.
; Return:     eax = TRUE or FALSE.

Method RadioSongs.IsRefused, uses xsi, pURL:PSTRING
  SetObject xsi
  invoke SgHash, pURL
  mov edx, eax
  mov ecx, [xsi].dSkips
  .if ecx > SONG_SKIPS
    mov ecx, SONG_SKIPS
  .endif
  xor eax, eax
  .while ecx != 0
    dec ecx
    .if [xsi].dSkip[xcx*sizeof(DWORD)] == edx
      inc eax
      .break
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSongs.Refuse
; Purpose:    Do not ask a station for titles any more.
; Arguments:  Arg1: -> Address.
; Return:     Nothing.

Method RadioSongs.Refuse, uses xsi, pURL:PSTRING
  SetObject xsi
  OCall xsi.IsRefused, pURL
  .if eax == FALSE
    invoke SgHash, pURL
    mov ecx, [xsi].dSkips
    and ecx, SONG_SKIPS - 1                             ;The oldest one is replaced
    mov [xsi].dSkip[xcx*sizeof(DWORD)], eax
    inc [xsi].dSkips
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSongs.Start
; Purpose:    Read the titles of a station in the background.
; Arguments:  Arg1: -> Address.
; Return:     Nothing.

Method RadioSongs.Start, uses xbx xsi, pURL:PSTRING
  SetObject xsi
  OCall xsi.Stop
  .if [xsi].hThread != 0
    invoke CloseHandle, [xsi].hThread
    m2z [xsi].hThread
  .endif
  MemAlloc sizeof(SONG_JOB), MEM_INIT_ZERO
  mov xbx, xax
  .if xbx != NULL
    mov [xbx].SONG_JOB.dRefs, 2
    m2m [xbx].SONG_JOB.dRequest, [xsi].dRequest, eax
    m2m [xbx].SONG_JOB.hNotify, [xsi].hNotify, xax
    invoke StrCCopy, addr [xbx].SONG_JOB.cURL, pURL, MAX_URL_CHARS - 1
    mov [xsi].dStartTick, $32($invoke(GetTickCount))
    invoke CreateThread, NULL, 0, offset SgThread, xbx, 0, NULL
    mov [xsi].hThread, xax
    .if xax == 0
      MemFree xbx
    .else
      mov [xsi].pJob, xbx
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     RadioSongs.Stop
; Purpose:    End the connection. Messages on the way get stale.
; Arguments:  None.
; Return:     Nothing.

Method RadioSongs.Stop, uses xbx xsi
  SetObject xsi
  inc [xsi].dRequest
  mov xbx, [xsi].pJob
  .if xbx != NULL
    mov [xbx].SONG_JOB.dQuit, TRUE
    invoke SgRelease, xbx
    m2z [xsi].pJob
  .endif
MethodEnd
