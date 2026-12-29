; ==================================================================================================
; Title:      RadioRelay.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm Radio: open a stream, also of AAC stations that start slowly.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - BASS needs 50 to 80 kB to recognize AAC. If a station sends without a head start, only as
;               fast as it plays, BASS gives up after a few seconds with BASS_ERROR_FILEFORM.
;             - Then, and only then, the station is opened again by a thread of Radio (RlThread). It
;               collects the first RELAY_BYTES, for RELAY_TIME at most. BASS reads from this thread, over
;               a connection inside the PC (127.0.0.1), and gets the collected data at once. All other
;               data is passed on unchanged. So titles, buffering and cancelling remain the work of BASS.
;             - Only AAC is treated this way. A web page or another format fails at once, as before.
;             - The thread accepts one connection, only from this PC and only with the right address.
;             - RADIO_RELAY belongs to the thread and to the caller, the last one releases it. The thread
;               uses nothing else. If the user stops, the caller does not wait for it: it ends by itself,
;               after a timeout in the worst case.
; ==================================================================================================


RELAY_BYTES       equ   48000                           ;Collect this before BASS gets the first data
RELAY_TIME        equ   12000                           ;ms, but not longer
RELAY_OPEN_TIME   equ   12000                           ;ms until the station has answered
RELAY_BUFFER      equ   65536
RELAY_TEXT        equ   4096                            ;Header and playlist

;RADIO_RELAY.dState
RLS_WORKING       equ   0
RLS_READY         equ   1                               ;BASS can connect to dPort
RLS_FAILED        equ   2

RADIO_RELAY struct
  dRefs           DWORD     ?                           ;Users (interlocked)
  dState          DWORD     ?
  dStop           DWORD     ?                           ;TRUE = nobody waits any more
  dPort           DWORD     ?
  dToken          DWORD     ?                           ;Part of the address
  hSession        HINTERNET ?
  hConnect        HINTERNET ?
  hRequest        HINTERNET ?
  cURL            CHR       MAX_URL_CHARS dup(?)
  cType           CHR       128 dup(?)
  bText           CHRA      RELAY_TEXT + 1 dup(?)
  bData           BYTE      RELAY_BUFFER dup(?)
RADIO_RELAY ends
PRADIO_RELAY typedef ptr RADIO_RELAY

.const
;Lines of the header that BASS needs for the name and the titles of the station
szRlNames         db    "icy-metaint", 0, "icy-name", 0, "icy-genre", 0, "icy-br", 0, "icy-url", 0, 0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  RlRelease
; Purpose:    Release a RADIO_RELAY if the other user has finished, too.
; Arguments:  Arg1: -> RADIO_RELAY.
; Return:     Nothing.

RlRelease proc uses xsi pRelay:PRADIO_RELAY
  mov xsi, pRelay
  lock dec [xsi].RADIO_RELAY.dRefs
  .if ZERO?
    MemFree xsi
  .endif
  ret
RlRelease endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlClose
; Purpose:    Close the connection to the station.
; Arguments:  Arg1: -> RADIO_RELAY.
; Return:     Nothing.

RlClose proc uses xsi pRelay:PRADIO_RELAY
  mov xsi, pRelay
  .if [xsi].RADIO_RELAY.hRequest != NULL
    invoke WinHttpCloseHandle, [xsi].RADIO_RELAY.hRequest
    m2z [xsi].RADIO_RELAY.hRequest
  .endif
  .if [xsi].RADIO_RELAY.hConnect != NULL
    invoke WinHttpCloseHandle, [xsi].RADIO_RELAY.hConnect
    m2z [xsi].RADIO_RELAY.hConnect
  .endif
  .if [xsi].RADIO_RELAY.hSession != NULL
    invoke WinHttpCloseHandle, [xsi].RADIO_RELAY.hSession
    m2z [xsi].RADIO_RELAY.hSession
  .endif
  ret
RlClose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlRequest
; Purpose:    Request cURL and wait for the header of the answer.
; Arguments:  Arg1: -> RADIO_RELAY. cType receives the content type.
; Return:     eax = TRUE if the server has answered with success.

RlRequest proc uses xbx xsi pRelay:PRADIO_RELAY
  local Parts:CAST_URL, cHost[256]:CHR, dValue:DWORD, dSize:DWORD, dSecure:DWORD

  mov xsi, pRelay
  assume xsi:PRADIO_RELAY
  invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0
  .if xax == NULL                                       ;Before Windows 8.1
    invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0
  .endif
  mov [xsi].hSession, xax
  .if xax == NULL
    ret
  .endif
  invoke WinHttpSetTimeouts, [xsi].hSession, 5000, 5000, 5000, 10000
  invoke MemZero, addr Parts, sizeof(Parts)
  mov Parts.dwStructSize, sizeof(Parts)
  lea xax, cHost
  mov Parts.lpszHostName, xax
  mov Parts.dwHostNameLength, lengthof(cHost)
  mov Parts.dwUrlPathLength, -1
  mov Parts.dwExtraInfoLength, -1
  invoke WinHttpCrackUrl, addr [xsi].cURL, 0, 0, addr Parts
  .if eax == FALSE
    ret
  .endif
  movzx ebx, Parts.nPort
  invoke WinHttpConnect, [xsi].hSession, addr cHost, bx, 0
  mov [xsi].hConnect, xax
  .if xax == NULL
    ret
  .endif
  m2z dSecure
  .if Parts.nScheme == INTERNET_SCHEME_HTTPS
    mov dSecure, WINHTTP_FLAG_SECURE
  .endif
  mov xbx, Parts.lpszUrlPath                            ;-> Path and all that follows
  .if xbx == NULL || CHR ptr [xbx] == 0
    lea xbx, $OfsCStr("/")
  .endif
  invoke WinHttpOpenRequest, [xsi].hConnect, $OfsCStr("GET"), xbx, NULL, NULL, NULL, dSecure
  mov [xsi].hRequest, xax
  .if xax == NULL
    ret
  .endif
  mov dValue, 2                                         ;Some stations redirect from https to http
  invoke WinHttpSetOption, [xsi].hRequest, 88, addr dValue, sizeof(DWORD)  ;WINHTTP_OPTION_REDIRECT_POLICY
  invoke WinHttpSendRequest, [xsi].hRequest, $OfsCStr("Icy-MetaData: 1"), -1, NULL, 0, 0, 0
  .if eax != FALSE
    invoke WinHttpReceiveResponse, [xsi].hRequest, NULL
  .endif
  .if eax == FALSE
    ret
  .endif
  m2z dValue
  mov dSize, sizeof(DWORD)
  invoke WinHttpQueryHeaders, [xsi].hRequest, WINHTTP_QUERY_STATUS_CODE or WINHTTP_QUERY_FLAG_NUMBER, \
                              NULL, addr dValue, addr dSize, NULL
  .if dValue < 200 || dValue > 299
    xor eax, eax
    ret
  .endif
  mov dSize, sizeof(RADIO_RELAY.cType) - sizeof(CHR)
  invoke WinHttpQueryHeaders, [xsi].hRequest, 1, NULL, addr [xsi].cType, addr dSize, NULL  ;Content-Type
  .if eax == FALSE
    m2z [xsi].cType[0]
  .endif
  assume xsi:NOTHING
  mov eax, TRUE
  ret
RlRequest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlPlaylist
; Purpose:    Read a playlist (.m3u or .pls) and put its first address into cURL.
; Arguments:  Arg1: -> RADIO_RELAY.
; Return:     eax = TRUE if there is an address.

RlPlaylist proc uses xbx xdi xsi pRelay:PRADIO_RELAY
  local dSize:DWORD, dRead:DWORD, dStart:DWORD

  mov xsi, pRelay
  mov dStart, $32($invoke(GetTickCount))
  xor ebx, ebx
  .while ebx < RELAY_TEXT
    mov dSize, RELAY_TEXT
    sub dSize, ebx
    invoke WinHttpReadData, [xsi].RADIO_RELAY.hRequest, addr [xsi].RADIO_RELAY.bText[xbx], dSize, addr dRead
    .break .if eax == FALSE || dRead == 0
    add ebx, dRead
    invoke GetTickCount
    sub eax, dStart
    .break .if eax > 5000
  .endw
  m2z CHRA ptr [xsi].RADIO_RELAY.bText[xbx]
  lea xdi, [xsi].RADIO_RELAY.bText                      ;"http" at the begin of a line or after "="
  xor ebx, ebx
  .while CHRA ptr [xdi] != 0
    mov eax, [xdi]
    or eax, 20202020h
    .if (ebx < 32 || ebx == "=") && eax == "ptth"
      xor ebx, ebx
      .while ebx < MAX_URL_CHARS - 1
        movzx eax, CHRA ptr [xdi + xbx]
        .break .if eax <= 32
        mov [xsi].RADIO_RELAY.cURL[sizeof(CHR)*xbx], ax
        inc ebx
      .endw
      m2z [xsi].RADIO_RELAY.cURL[sizeof(CHR)*xbx]
      mov eax, TRUE
      ret
    .endif
    movzx ebx, CHRA ptr [xdi]
    inc xdi
  .endw
  xor eax, eax
  ret
RlPlaylist endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlHeader
; Purpose:    Write the header for BASS to bText.
; Arguments:  Arg1: -> RADIO_RELAY.
; Return:     eax = Number of BYTEs.

RlHeader proc uses xbx xdi xsi pRelay:PRADIO_RELAY
  local cName[32]:CHR, cValue[512]:CHR, dSize:DWORD

  mov xsi, pRelay
  lea xdi, [xsi].RADIO_RELAY.bText
  invoke wsprintfA, xdi, $OfsCStrA("HTTP/1.0 200 OK", 13, 10, "Content-Type: %S", 13, 10), \
                    addr [xsi].RADIO_RELAY.cType
  add xdi, xax
  lea xbx, szRlNames
  .while CHRA ptr [xbx] != 0
    invoke MultiByteToWideChar, 1252, 0, xbx, -1, addr cName, lengthof(cName)
    mov dSize, sizeof(cValue) - sizeof(CHR)
    invoke WinHttpQueryHeaders, [xsi].RADIO_RELAY.hRequest, 65535, addr cName, addr cValue, addr dSize, NULL
    .if eax != FALSE                                    ;65535 = WINHTTP_QUERY_CUSTOM
      invoke StrLengthA, xbx
      invoke MemClone, xdi, xbx, eax
      invoke StrLengthA, xbx
      add xdi, xax
      mov WORD ptr [xdi], " :"
      add xdi, 2
      invoke WideCharToMultiByte, CP_ACP, 0, addr cValue, -1, xdi, 512, NULL, NULL
      .if eax != 0
        dec eax
        add xdi, xax
      .endif
      mov WORD ptr [xdi], 0A0Dh
      add xdi, 2
    .endif
    invoke StrLengthA, xbx
    lea xbx, [xbx + xax + 1]
  .endw
  mov WORD ptr [xdi], 0A0Dh
  add xdi, 2
  lea xax, [xsi].RADIO_RELAY.bText
  sub xdi, xax
  mov eax, edi
  ret
RlHeader endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlAccept
; Purpose:    Wait for the connection of BASS and read its request.
; Arguments:  Arg1: -> RADIO_RELAY.
;             Arg2: Socket that listens.
; Return:     xax = Socket or INVALID_SOCKET.

RlAccept proc uses xbx xdi xsi pRelay:PRADIO_RELAY, hListen:POINTER
  local dStart:DWORD, dValue:DWORD, cPath[32]:CHRA, bRequest[2048]:BYTE

  mov xsi, pRelay
  invoke wsprintfA, addr cPath, $OfsCStrA("GET /%08X "), [xsi].RADIO_RELAY.dToken
  mov dStart, $32($invoke(GetTickCount))
  .while [xsi].RADIO_RELAY.dStop == FALSE
    invoke GetTickCount
    sub eax, dStart
    .break .if eax > 5000
    invoke accept, hListen, NULL, NULL
    .if xax == INVALID_SOCKET
      invoke Sleep, 10
      .continue
    .endif
    mov xbx, xax
    m2z dValue
    invoke ioctlsocket, xbx, FIONBIO, addr dValue
    mov dValue, 3000
    invoke setsockopt, xbx, SOL_SOCKET, SO_RCVTIMEO, addr dValue, sizeof(DWORD)
    mov dValue, 30000
    invoke setsockopt, xbx, SOL_SOCKET, SO_SNDTIMEO, addr dValue, sizeof(DWORD)
    xor edi, edi
    .while edi < sizeof(bRequest)
      mov ecx, sizeof(bRequest)
      sub ecx, edi
      mov dValue, ecx
      invoke recv, xbx, addr bRequest[xdi], dValue, 0
      .break .if SDWORD ptr eax <= 0
      add edi, eax
      .break .if edi >= 4 && DWORD ptr bRequest[xdi - 4] == 0A0D0A0Dh
    .endw
    .if edi > 16
      invoke StrLengthA, addr cPath
      invoke StrCCompA, addr bRequest, addr cPath, eax
      .if eax == 0
        mov xax, xbx
        ret
      .endif
    .endif
    invoke closesocket, xbx                             ;Somebody else
  .endw
  mov xax, INVALID_SOCKET
  ret
RlAccept endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlSend
; Purpose:    Send data to BASS.
; Arguments:  Arg1: Socket.
;             Arg2: -> Data.
;             Arg3: Number of BYTEs.
; Return:     eax = FALSE if BASS has closed the connection.

RlSend proc uses xbx xdi hSock:POINTER, pData:POINTER, dSize:DWORD
  mov xdi, pData
  mov ebx, dSize
  .while ebx != 0
    invoke send, hSock, xdi, ebx, 0
    .if SDWORD ptr eax <= 0
      xor eax, eax
      ret
    .endif
    sub ebx, eax
    add xdi, xax
  .endw
  mov eax, TRUE
  ret
RlSend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlPass
; Purpose:    Collect the first data and send it, then pass on all that follows.
; Arguments:  Arg1: -> RADIO_RELAY.
;             Arg2: Socket.
; Return:     Nothing. The station or BASS has closed the connection.

RlPass proc uses xbx xdi xsi pRelay:PRADIO_RELAY, hSock:POINTER
  local dStart:DWORD, dAvail:DWORD, dRead:DWORD

  mov xsi, pRelay
  mov dStart, $32($invoke(GetTickCount))
  xor ebx, ebx                                          ;ebx = BYTEs not sent yet
  xor edi, edi                                          ;edi = TRUE: all collected
  .while [xsi].RADIO_RELAY.dStop == FALSE
    m2z dAvail
    invoke WinHttpQueryDataAvailable, [xsi].RADIO_RELAY.hRequest, addr dAvail
    .break .if eax == FALSE || dAvail == 0
    mov ecx, RELAY_BUFFER
    sub ecx, ebx
    .if dAvail > ecx
      mov dAvail, ecx
    .endif
    m2z dRead
    invoke WinHttpReadData, [xsi].RADIO_RELAY.hRequest, addr [xsi].RADIO_RELAY.bData[xbx], dAvail, addr dRead
    .break .if eax == FALSE || dRead == 0
    add ebx, dRead
    .if edi == FALSE
      invoke GetTickCount
      sub eax, dStart
      .if ebx >= RELAY_BYTES || eax >= RELAY_TIME
        inc edi
      .endif
    .endif
    .if edi != FALSE
      invoke RlSend, hSock, addr [xsi].RADIO_RELAY.bData, ebx
      .if eax == FALSE
        ret
      .endif
      xor ebx, ebx
    .endif
  .endw
  .if ebx != 0
    invoke RlSend, hSock, addr [xsi].RADIO_RELAY.bData, ebx
  .endif
  ret
RlPass endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RlThread
; Purpose:    Thread of a relay.
; Arguments:  Arg1: -> RADIO_RELAY.
; Return:     eax = 0.

RlThread proc uses xbx xdi xsi pRelay:PRADIO_RELAY
  local Data:WSADATA, Addr_:sockaddr_in, dValue:DWORD

  mov xsi, pRelay
  assume xsi:PRADIO_RELAY
  mov xdi, INVALID_SOCKET                               ;xdi = socket
  invoke WSAStartup, 202h, addr Data
  .if eax != 0
    jmp @@Exit
  .endif

  xor ebx, ebx
  .while TRUE
    invoke RlRequest, xsi
    test eax, eax
    jz @@Clean
    invoke StrStrI, addr [xsi].cType, $OfsCStr("aac")   ;audio/aac, aacp, x-aac ...
    .break .if xax != NULL
    invoke StrStrI, addr [xsi].cType, $OfsCStr("mpegurl")
    .if xax == NULL
      invoke StrStrI, addr [xsi].cType, $OfsCStr("scpls")
    .endif
    .if xax == NULL || ebx != 0 || [xsi].dStop != FALSE
      jmp @@Clean
    .endif
    invoke RlPlaylist, xsi
    test eax, eax
    jz @@Clean
    invoke RlClose, xsi
    inc ebx
  .endw

  ;Listen at a free port, only for this PC
  invoke socket, AF_INET, SOCK_STREAM, 0
  mov xdi, xax
  .if xax == INVALID_SOCKET
    jmp @@Clean
  .endif
  invoke MemZero, addr Addr_, sizeof(Addr_)
  mov Addr_.sin_family, AF_INET
  mov DWORD ptr Addr_.sin_addr, 0100007Fh               ;127.0.0.1
  invoke bind, xdi, addr Addr_, sizeof(Addr_)
  test eax, eax
  jnz @@Clean
  invoke listen, xdi, 2
  test eax, eax
  jnz @@Clean
  mov dValue, sizeof(Addr_)
  invoke getsockname, xdi, addr Addr_, addr dValue
  test eax, eax
  jnz @@Clean
  mov dValue, 1
  invoke ioctlsocket, xdi, FIONBIO, addr dValue
  movzx eax, Addr_.sin_port
  xchg al, ah
  mov [xsi].dPort, eax
  mov [xsi].dState, RLS_READY

  invoke RlAccept, xsi, xdi
  mov xbx, xax
  invoke closesocket, xdi
  mov xdi, xbx
  .if xdi != INVALID_SOCKET
    mov dValue, RADIO_READTIMEOUT
    invoke WinHttpSetOption, [xsi].hRequest, 6, addr dValue, sizeof(DWORD)  ;WINHTTP_OPTION_RECEIVE_TIMEOUT
    invoke RlHeader, xsi
    mov ebx, eax
    invoke RlSend, xdi, addr [xsi].bText, ebx
    .if eax != FALSE
      invoke RlPass, xsi, xdi
    .endif
  .endif

@@Clean:
  .if xdi != INVALID_SOCKET
    invoke closesocket, xdi
  .endif
  invoke WSACleanup
@@Exit:
  .if [xsi].dState == RLS_WORKING
    mov [xsi].dState, RLS_FAILED
  .endif
  assume xsi:NOTHING
  invoke RlClose, xsi
  invoke RlRelease, xsi
  xor eax, eax
  ret
RlThread endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RadioOpenURL
; Purpose:    Same as BASS_StreamCreateURL, but also for AAC stations that start slowly.
; Arguments:  Arg1: -> RADIO_OPEN.
; Return:     eax = Stream or 0. BASS_ErrorGetCode returns the error.

RadioOpenURL proc uses xbx xdi xsi pOpen:PRADIO_OPEN
  local cLocal[64]:CHR, dStream:DWORD, dStart:DWORD, qTick:QWORD

  mov xdi, pOpen
  assume xdi:PRADIO_OPEN
  mov ebx, [xdi].dUser
  invoke BASS_StreamCreateURL, [xdi].pURL, 0, [xdi].dFlags, NULL, xbx
  mov dStream, eax
  .if eax != 0
    ret
  .endif
  invoke BASS_ErrorGetCode
  .if eax != BASS_ERROR_FILEFORM
    xor eax, eax
    ret
  .endif
  invoke RadioIsLive, xdi
  .if eax == FALSE
    ret
  .endif

  MemAlloc sizeof(RADIO_RELAY)
  .if xax == NULL
    ret
  .endif
  mov xsi, xax
  assume xsi:PRADIO_RELAY
  mov [xsi].dRefs, 2
  mov [xsi].dState, RLS_WORKING
  mov [xsi].dStop, FALSE
  m2z [xsi].hSession
  m2z [xsi].hConnect
  m2z [xsi].hRequest
  invoke StrCCopy, addr [xsi].cURL, [xdi].pURL, MAX_URL_CHARS - 1
  invoke QueryPerformanceCounter, addr qTick
  mov eax, DWORD ptr qTick
  imul eax, eax, 9E3779B1h
  xor eax, esi
  mov [xsi].dToken, eax
  invoke CreateThread, NULL, 0, offset RlThread, xsi, 0, NULL
  .if xax == 0
    MemFree xsi
    xor eax, eax
    ret
  .endif
  invoke CloseHandle, xax

  mov dStart, $32($invoke(GetTickCount))
  .while [xsi].dState == RLS_WORKING
    invoke Sleep, 20
    invoke RadioIsLive, xdi
    .break .if eax == FALSE
    invoke GetTickCount
    sub eax, dStart
    .break .if eax > RELAY_OPEN_TIME
  .endw
  .if [xsi].dState == RLS_READY
    invoke RadioIsLive, xdi
    .if eax != FALSE
      .if [xdi].hNotify != 0
        mov ebx, [xdi].dNumber
        invoke PostMessage, [xdi].hNotify, WM_RADIO_SLOW, xbx, 0
      .endif
      invoke wsprintf, addr cLocal, $OfsCStr("http://127.0.0.1:%u/%08X"), [xsi].dPort, [xsi].dToken
      mov ebx, [xdi].dUser
      invoke BASS_StreamCreateURL, addr cLocal, 0, [xdi].dFlags, NULL, xbx
      mov dStream, eax
    .endif
  .endif
  .if dStream == 0
    mov [xsi].dStop, TRUE
  .endif
  assume xsi:NOTHING
  assume xdi:NOTHING
  invoke RlRelease, xsi
  mov eax, dStream
  ret
RadioOpenURL endp

; --------------------------------------------------------------------------------------------------
; Procedure:  RadioIsLive
; Purpose:    Check if somebody is still waiting for the stream.
; Arguments:  Arg1: -> RADIO_OPEN.
; Return:     eax = TRUE or FALSE.

RadioIsLive proc uses xbx pOpen:PRADIO_OPEN
  mov xbx, pOpen
  mov xcx, [xbx].RADIO_OPEN.pNumber
  mov edx, [xcx]
  xor eax, eax
  .if edx == [xbx].RADIO_OPEN.dNumber
    mov xcx, [xbx].RADIO_OPEN.pStop
    .if xcx == NULL || DWORD ptr [xcx] == 0
      inc eax
    .endif
  .endif
  ret
RadioIsLive endp
