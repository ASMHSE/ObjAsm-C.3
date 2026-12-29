; ==================================================================================================
; Title:      RadioCastNet.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Network part of RadioCast: search, connection and messages of Google Cast devices.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             - Search: multicast DNS, service _googlecast._tcp.local. The question asks for an answer
;               to its own port, so no port has to be open.
;             - Connection: TLS 1.2 (Schannel) to port 8009. A Cast device has signed its certificate
;               itself, so it is not checked. Because of that, only addresses of the local network are
;               accepted, see CaIsLocal, and nothing secret is sent.
;             - Message: 4 BYTEs length (big endian) and a small protobuf with source, destination,
;               namespace and a JSON text.
;             - All data from the network are untrusted: each length is checked before it is used.
;             - The procedures of this file run in worker threads. They only post messages.
; ==================================================================================================


CAST_MDNS_ADDR    equ   0FB0000E0h                      ;224.0.0.251, network order
CAST_MDNS_PORT    equ   0E914h                          ;5353, network order
CAST_PORT         equ   8009
CAST_SEARCH_TIME  equ   4500                            ;ms
CAST_MAX_DEVICES  equ   12
CAST_MAX_FRAME    equ   65536                           ;Limit of the protocol
CAST_MAX_JSON     equ   8192                            ;Characters of a message to the device
CAST_IN_BYTES     equ   40000                           ;More than two TLS records
CAST_PLAIN_BYTES  equ   CAST_MAX_FRAME + 24000
CAST_OUT_BYTES    equ   32768
CAST_OUT_HEAD     equ   128                             ;Room for the header of the TLS record
MAX_CAST_ID       equ   72
MAX_CAST_NAME     equ   64
MAX_SESSION_CHARS equ   72

SEC_I_NO_CLIENT_CERT equ 00090320h                      ;SEC_I_INCOMPLETE_CREDENTIALS
CAST_TLS_FLAGS    equ   ISC_REQ_REPLAY_DETECT or ISC_REQ_SEQUENCE_DETECT or ISC_REQ_CONFIDENTIALITY or \
                        ISC_REQ_ALLOCATE_MEMORY or ISC_REQ_STREAM or ISC_REQ_MANUAL_CRED_VALIDATION

CAST_DEVICE struct
  cID             CHR       MAX_CAST_ID dup(?)          ;Stable identifier of the device
  cName           CHR       MAX_CAST_NAME dup(?)
  dAddr           DWORD     ?                           ;IPv4, network order, 0 = not known
  dPort           DWORD     ?
  dFound          DWORD     ?                           ;TRUE = the last search has found it
CAST_DEVICE ends
PCAST_DEVICE typedef ptr CAST_DEVICE

CAST_SEARCH struct
  hNotify         HWND      ?
  dCount          DWORD     ?
  Items           CAST_DEVICE CAST_MAX_DEVICES dup(<>)
CAST_SEARCH ends
PCAST_SEARCH typedef ptr CAST_SEARCH

CAST_KEEP struct                                        ;What must survive a lost connection
  cOwn            CHR       MAX_SESSION_CHARS dup(?)    ;Session started by Radio, empty = none
  dUsed           DWORD     ?                           ;TRUE = Radio has played or changed the volume. Until
                                                        ;  then cLevel and dMuteOld follow the device
  cLevel          CHR       24 dup(?)                   ;Volume before that, as received
  dMuteOld        DWORD     ?                           ;Mute state before that
  dMuteSet        DWORD     ?                           ;TRUE = Radio has changed the mute state
  dMuted          DWORD     ?                           ;  and this was it before
CAST_KEEP ends

CAST_PLAY struct
  cURL            CHR       MAX_URL_CHARS dup(?)
  cTitle          CHR       MAX_NAME_CHARS dup(?)
  cType           CHR       40 dup(?)                   ;Content type
  cSegments       CHR       16 dup(?)                   ;HLS: format of the segments
  dDetails        DWORD     ?                           ;TRUE = also send the members below
  cSubtitle       CHR       MAX_NAME_CHARS dup(?)       ;Style and country, may be empty
  cImage          CHR       512 dup(?)                  ;Address of the logo, may be empty
  dWidth          DWORD     ?                           ;  and its size
  dHeight         DWORD     ?
  cForce          CHR       MAX_SESSION_CHARS dup(?)    ;Session of an other app that may be ended
  dRequest        DWORD     ?
CAST_PLAY ends

;Kind of WM_CAST_NEWS
CN_STATE          equ   0
CN_BUSY           equ   1                               ;In use by an other app, the user must decide
CN_TAKEN          equ   2                               ;An other app has taken over the device
CN_ENDED          equ   3                               ;Somebody has ended the playback
CN_NOPLAY         equ   4                               ;The device cannot play this station
CN_NOLAUNCH       equ   5                               ;The player of the device does not start
CN_LOST           equ   6                               ;No connection any more, the thread ends
CN_SHARED         equ   8                               ;An other program plays in our player session
CN_RETRY          equ   7

;State of the playback
CP_NONE           equ   0
CP_STARTING       equ   1
CP_LOADING        equ   2
CP_BUFFERING      equ   3
CP_PLAYING        equ   4
CP_PAUSED         equ   5

CAST_NEWS struct
  dSession        DWORD     ?
  dKind           DWORD     ?                           ;CN_xxx
  dRequest        DWORD     ?
  dPlay           DWORD     ?                           ;CP_xxx
  sdLevel         SDWORD    ?                           ;0..100, -1 = not known
  dLevelBusy      DWORD     ?                           ;TRUE = the volume is still being changed
  dMuted          DWORD     ?                           ;Shown and wanted state, see CaMute
  dMuteNo         DWORD     ?                           ;Last command of RadioCast.SetMute in it
  dLevelNo        DWORD     ?                           ;  and of RadioCast.SetLevel
  dFixed          DWORD     ?                           ;TRUE = the volume cannot be changed
  dAddr           DWORD     ?
  dPort           DWORD     ?
  cApp            CHR       MAX_CAST_NAME dup(?)
  cSession        CHR       MAX_SESSION_CHARS dup(?)    ;Session of cApp
  Keep            CAST_KEEP <>
CAST_NEWS ends
PCAST_NEWS typedef ptr CAST_NEWS

CAST_JOB struct
  ;Shared with the GUI thread
  Lock_           CRITICAL_SECTION <>
  dRefs           DWORD     ?                           ;The object and the thread
  hWake           HANDLE    ?                           ;Event: there is a command
  dQuit           DWORD     ?                           ;Commands, protected by Lock_
  dStopCmd        DWORD     ?
  dPlayCmd        DWORD     ?
  sdLevelCmd      SDWORD    ?                           ;0..100, -1 = none
  dLevelCmdNo     DWORD     ?
  sdMuteCmd       SDWORD    ?                           ;TRUE, FALSE, -1 = none
  dMuteCmdNo      DWORD     ?
  dAwake          DWORD     ?                           ;TRUE = the PC was asleep, see RadioCast.Wake
  dWakeTick       DWORD     ?
  PlayCmd         CAST_PLAY <>
  ;Set before the thread starts
  hNotify         HWND      ?
  hPrev           HANDLE    ?                           ;Previous thread, it must end first
  dSession        DWORD     ?
  Device          CAST_DEVICE <>
  Keep            CAST_KEEP <>
  ;Used by the thread only
  Play            CAST_PLAY <>
  hSock           POINTER   ?                           ;0 = none
  hSockEvent      HANDLE    ?
  hCred           SecHandle <>
  hCtx            SecHandle <>
  dHasCred        DWORD     ?
  dHasCtx         DWORD     ?
  dHead           DWORD     ?                           ;TLS: size of header and trailer
  dTrail          DWORD     ?
  dIn             DWORD     ?                           ;BYTEs in bIn
  dPlain          DWORD     ?
  dReqNo          DWORD     ?                           ;Last request number
  dSeen           DWORD     ?                           ;Tick of the last message
  dPing           DWORD     ?
  dSince          DWORD     ?                           ;Tick of the connection
  dKnown          DWORD     ?                           ;TRUE = the state of the device was received
  dFixed          DWORD     ?
  dMuted          DWORD     ?                           ;As reported by the device
  dMuteSeen       DWORD     ?                           ;TRUE = dMuted was received
  dMuteWant       DWORD     ?                           ;State while Radio plays
  dMuteNo         DWORD     ?
  sdMuteReq       SDWORD    ?                           ;0 = no request, -1 = sent, but the connection was lost
  dMuteSent       DWORD     ?
  dMuteTick       DWORD     ?
  dMuteOwn        DWORD     ?                           ;Last tick with a session of Radio
  sdLevel         SDWORD    ?
  sdMine          SDWORD    ?                           ;Last level while Radio used the device, -1 = none.
  dMuteMine       DWORD     ?                           ;  Mute state at that time
  sdStep          SDWORD    ?                           ;Level of the last step
  dRestore        DWORD     ?                           ;TRUE = taken over: restore once, see CaRestoreOnce
  dFresh          DWORD     ?                           ;TRUE = no state since the connection
  dFreshMedia     DWORD     ?                           ;TRUE = no state of our media since then
  sdTarget        SDWORD    ?                           ;Volume wanted by the user, -1 = none
  sdBefore        SDWORD    ?                           ;Level before the last step
  sdAsked         SDWORD    ?                           ;sdTarget at that time
  dLevelNo        DWORD     ?
  dLevelReq       DWORD     ?
  dLevelTick      DWORD     ?
  dIdle           DWORD     ?
  dPend           DWORD     ?                           ;TRUE = Play must be sent
  dStopNow        DWORD     ?
  dStopping       DWORD     ?
  dStopTick       DWORD     ?
  dLaunchReq      DWORD     ?
  dLaunchTick     DWORD     ?
  dAdopt          DWORD     ?                           ;The connection was lost during the start
  dLoadReq        DWORD     ?
  dLoadTick       DWORD     ?
  dMedia          DWORD     ?                           ;mediaSessionId
  dOldMedia       DWORD     ?
  dLoadId         DWORD     ?                           ;Request number of the last LOAD, 0 = none
  dMediaSure      DWORD     ?                           ;TRUE = dMedia is from the answer to this LOAD
  dReloads        DWORD     ?
  dReloadTick     DWORD     ?                           ;0 = no reload
  dPlayTick       DWORD     ?
  dPlay           DWORD     ?
  dQuitStage      DWORD     ?
  dQuitTick       DWORD     ?
  cApp            CHR       MAX_CAST_NAME dup(?)
  cAppId          CHR       MAX_CAST_NAME dup(?)
  cSession        CHR       MAX_SESSION_CHARS dup(?)
  cBefore         CHR       MAX_SESSION_CHARS dup(?)    ;Session before the start
  cTransport      CHR       MAX_SESSION_CHARS dup(?)
  cJoined         CHR       MAX_SESSION_CHARS dup(?)
  cLevel          CHR       24 dup(?)
  cSource         CHR       128 dup(?)                  ;Received message
  cSpace          CHR       128 dup(?)
  cJson           CHR       CAST_MAX_JSON dup(?)        ;Message to send
  cText           CHR       CAST_MAX_FRAME + 1 dup(?)   ;Received JSON text
  bIn             BYTE      CAST_IN_BYTES dup(?)
  bPlain          BYTE      CAST_PLAIN_BYTES dup(?)
  bOut            BYTE      CAST_OUT_BYTES dup(?)
CAST_JOB ends
PCAST_JOB typedef ptr CAST_JOB

CAST_CHECK struct                                       ;Test of a station, see CaCheckThread
  hNotify         HWND      ?
  dError          DWORD     ?                           ;BASS_OK, BASS error code or CAST_NOFORMAT
  Play            CAST_PLAY <>
  cBase           CHR       MAX_URL_CHARS dup(?)
  bText           BYTE      8192 dup(?)
  cText           CHR       8193 dup(?)
CAST_CHECK ends
PCAST_CHECK typedef ptr CAST_CHECK

CAST_NOFORMAT     equ   1000                            ;The station works, but not for a Cast device

if TARGET_BITNESS eq 32
  ;In winhttp.inc, nPort is not aligned to 4 BYTEs with 32 bits. Windows refuses the size
  CAST_URL struct
    dwStructSize      DWORD     ?
    lpszScheme        POINTER   ?
    dwSchemeLength    DWORD     ?
    nScheme           DWORD     ?
    lpszHostName      POINTER   ?
    dwHostNameLength  DWORD     ?
    nPort             WORD      ?
    wPadding          WORD      ?
    lpszUserName      POINTER   ?
    dwUserNameLength  DWORD     ?
    lpszPassword      POINTER   ?
    dwPasswordLength  DWORD     ?
    lpszUrlPath       POINTER   ?
    dwUrlPathLength   DWORD     ?
    lpszExtraInfo     POINTER   ?
    dwExtraInfoLength DWORD     ?
  CAST_URL ends
else
  CAST_URL typedef URL_COMPONENTS
endif

IPADDR_ROW struct                                       ;MIB_IPADDRROW
  dAddr           DWORD     ?
  dIndex          DWORD     ?
  dMask           DWORD     ?
  dBroadcast      DWORD     ?
  dReassembly     DWORD     ?
  dType           DWORD     ?
IPADDR_ROW ends

CAST_FDSET struct                                       ;fd_set with one socket
  dCount          DWORD     ?
if TARGET_BITNESS eq 64
  dPadding        DWORD     ?
endif
  hSocket         POINTER   ?
CAST_FDSET ends

CAST_WAKE_TIME    equ   60000                           ;ms: try to connect after sleep
CAST_ROWS         equ   64

GetIpAddrTable    proto WIN_STD_CALL_CONV :POINTER, :POINTER, :DWORD
WSAEventSelect    proto WIN_STD_CALL_CONV :POINTER, :HANDLE, :DWORD
% includelib &LibPath&Windows\WS2_32.lib
% includelib &LibPath&Windows\iphlpapi.lib
% includelib &LibPath&Windows\Secur32.lib

CStr szCaMain,    "receiver-0"
CStr szCaConnect, "urn:x-cast:com.google.cast.tp.connection"
CStr szCaBeat,    "urn:x-cast:com.google.cast.tp.heartbeat"
CStr szCaReceiver, "urn:x-cast:com.google.cast.receiver"
CStr szCaMedia,   "urn:x-cast:com.google.cast.media"
CStr szCaSender,  "sender-radio"
CStr szCaPlayer,  "CC1AD845"                            ;Default Media Receiver
CStr szCaHls,     "application/x-mpegURL"

.const
;Question: PTR record of _googlecast._tcp.local, answer to this port
bCaQuery          db    0,0, 0,0, 0,1, 0,0, 0,0, 0,0
                  db    11, "_googlecast", 4, "_tcp", 5, "local", 0, 0,12, 80h,1
CAQUERY_BYTES     equ   $ - bCaQuery
szCaService       db    "_googlecast._tcp", 0

.code
; ==================================================================================================
;    JSON
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CaFind
; Purpose:    Find a member of an object.
; Arguments:  Arg1: -> Text, starting with "{", or NULL.
;             Arg2: -> Name of the member.
; Return:     xax -> Value or NULL.

CaFind proc uses xbx xsi pText:PSTRING, pKey:PSTRING
  local cKey[40]:CHR

  .if pText == NULL
    xor eax, eax
    ret
  .endif
  invoke FdJsonSpace, pText
  mov xsi, xax
  .if CHR ptr [xsi] != "{"
    xor eax, eax
    ret
  .endif
  .while TRUE
    add xsi, sizeof(CHR)                                ;After "{" or ","
    invoke FdJsonSpace, xsi
    mov xcx, xax
    invoke FdJsonString, xcx, addr cKey, lengthof(cKey)
    .break .if xax == NULL
    mov xcx, xax
    invoke FdJsonSpace, xcx
    .if CHR ptr [xax] != ":"
      xor eax, eax
      ret
    .endif
    lea xcx, [xax + sizeof(CHR)]
    invoke FdJsonSpace, xcx
    mov xbx, xax
    invoke StrComp, addr cKey, pKey
    .if eax == 0
      mov xax, xbx
      ret
    .endif
    invoke FdJsonSkip, xbx
    .break .if xax == NULL
    mov xcx, xax
    invoke FdJsonSpace, xcx
    mov xsi, xax
    .if CHR ptr [xsi] != ","
      xor eax, eax
      ret
    .endif
  .endw
  ret
CaFind endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaFirst
; Purpose:    Return the first element of an array.
; Arguments:  Arg1: -> Text, starting with "[", or NULL.
; Return:     xax -> Element or NULL.

CaFirst proc pText:PSTRING
  .if pText == NULL
    xor eax, eax
    ret
  .endif
  invoke FdJsonSpace, pText
  .if CHR ptr [xax] == "["
    lea xcx, [xax + sizeof(CHR)]
    invoke FdJsonSpace, xcx
    .if CHR ptr [xax] == "]"
      xor eax, eax
    .endif
  .else
    xor eax, eax
  .endif
  ret
CaFirst endp

; --------------------------------------------------------------------------------------------------
; Procedures: CaGetText, CaGetNumber, CaGetBool
; Purpose:    Read a member of an object.
; Arguments:  Arg1: -> Text of the object or NULL.
;             Arg2: -> Name of the member.
;             Arg3, Arg4: CaGetText: -> buffer, characters. It is empty if there is no such text.
; Return:     CaGetNumber: eax = number or 0. CaGetBool: eax = TRUE or FALSE.

CaGetText proc uses xbx pText:PSTRING, pKey:PSTRING, pBuffer:PSTRING, dChars:DWORD
  mov xbx, pBuffer
  m2z CHR ptr [xbx]
  invoke CaFind, pText, pKey
  .if xax != NULL && CHR ptr [xax] == 22h
    mov xcx, xax
    invoke FdJsonString, xcx, xbx, dChars
    .if xax == NULL
      m2z CHR ptr [xbx]
    .endif
  .endif
  ret
CaGetText endp

CaGetNumber proc pText:PSTRING, pKey:PSTRING
  invoke CaFind, pText, pKey
  .if xax != NULL
    mov xcx, xax
    invoke FdJsonNumber, xcx
  .endif
  ret
CaGetNumber endp

CaGetBool proc pText:PSTRING, pKey:PSTRING
  invoke CaFind, pText, pKey
  .if xax != NULL
    movzx ecx, CHR ptr [xax]
    xor eax, eax
    .if ecx == "t"
      inc eax
    .endif
  .endif
  ret
CaGetBool endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaPercent
; Purpose:    Convert a number like 0.949999988 to percent.
; Arguments:  Arg1: -> Text.
; Return:     eax = 0..100, -1 = no number.

CaPercent proc uses xbx pText:PSTRING
  mov xdx, pText
  .if CHR ptr [xdx] < "0" || CHR ptr [xdx] > "9"
    mov eax, -1
    ret
  .endif
  xor ebx, ebx
  .while ebx < 24                                       ;Very small, like 9.9e-05
    movzx eax, CHR ptr [xdx + sizeof(CHR)*xbx]
    .break .if (eax < "0" || eax > "9") && eax != "."
    inc ebx
  .endw
  .if eax == "e" || eax == "E"
    xor eax, eax
    ret
  .endif
  .if CHR ptr [xdx] != "0"
    mov eax, 100                                        ;1.0 is the maximum
    ret
  .endif
  xor eax, eax
  .if CHR ptr [xdx + sizeof(CHR)] == "."
    add xdx, 2*sizeof(CHR)
    mov ecx, 3                                          ;Digits
    .while ecx != 0
      imul eax, eax, 10
      .if CHR ptr [xdx] >= "0" && CHR ptr [xdx] <= "9"
        movzx ebx, CHR ptr [xdx]
        lea eax, [eax + ebx - "0"]
        add xdx, sizeof(CHR)
      .endif
      dec ecx
    .endw
    add eax, 5
    xor edx, edx
    mov ecx, 10
    div ecx
  .endif
  ret
CaPercent endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaCatEscaped
; Purpose:    Append a text to a JSON text.
; Arguments:  Arg1: -> Buffer for CAST_MAX_JSON characters.
;             Arg2: -> Text.
; Return:     Nothing.

CaCatEscaped proc uses xbx xdi xsi pBuffer:PSTRING, pText:PSTRING
  mov xdi, pBuffer
  invoke StrLength, xdi
  mov ebx, eax                                          ;ebx = used characters
  lea xdi, [xdi + sizeof(CHR)*xbx]
  mov xsi, pText
  .while CHR ptr [xsi] != 0 && ebx < CAST_MAX_JSON - 3
    movzx eax, CHR ptr [xsi]
    .if eax < 20h
      mov eax, " "
    .elseif eax == 22h || eax == "\"
      mov CHR ptr [xdi], "\"
      add xdi, sizeof(CHR)
      inc ebx
    .endif
    mov CHR ptr [xdi], ax
    add xdi, sizeof(CHR)
    add xsi, sizeof(CHR)
    inc ebx
  .endw
  m2z CHR ptr [xdi]
  ret
CaCatEscaped endp

; ==================================================================================================
;    Search
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CaIsLocal
; Purpose:    Check if an address belongs to a local network.
; Arguments:  Arg1: IPv4 address, network order.
; Return:     eax = TRUE or FALSE.

CaIsLocal proc dAddr:DWORD
  mov ecx, dAddr
  movzx edx, ch
  movzx ecx, cl
  xor eax, eax
  .if ecx == 10 || ecx == 127
    inc eax
  .elseif ecx == 192 && edx == 168
    inc eax
  .elseif ecx == 169 && edx == 254
    inc eax
  .elseif ecx == 172 && edx >= 16 && edx <= 31
    inc eax
  .endif
  ret
CaIsLocal endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaParseAddr
; Purpose:    Convert "a.b.c.d".
; Arguments:  Arg1: -> Text.
; Return:     eax = Address, network order. 0 = not valid.

CaParseAddr proc uses xbx xdi pText:PSTRING
  mov xdx, pText
  xor edi, edi                                          ;edi = address
  xor ebx, ebx                                          ;ebx = part
  .while ebx < 4
    xor eax, eax
    .if CHR ptr [xdx] < "0" || CHR ptr [xdx] > "9"
      ret
    .endif
    .while CHR ptr [xdx] >= "0" && CHR ptr [xdx] <= "9" && eax < 256
      movzx ecx, CHR ptr [xdx]
      imul eax, eax, 10
      lea eax, [eax + ecx - "0"]
      add xdx, sizeof(CHR)
    .endw
    .if eax > 255
      xor eax, eax
      ret
    .endif
    lea ecx, [8*ebx]
    shl eax, cl
    or edi, eax
    inc ebx
    .if ebx < 4
      .if CHR ptr [xdx] != "."
        xor eax, eax
        ret
      .endif
      add xdx, sizeof(CHR)
    .endif
  .endw
  .if CHR ptr [xdx] != 0
    xor edi, edi
  .endif
  mov eax, edi
  ret
CaParseAddr endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaDnsName
; Purpose:    Read a name of a DNS message.
; Arguments:  Arg1: -> Message.
;             Arg2: Its size.
;             Arg3: Position of the name.
;             Arg4: -> Buffer for 256 BYTEs: the name in lower case.
; Return:     eax = Position behind the name, 0 = not valid.

CaDnsName proc uses xbx xdi xsi pData:POINTER, dSize:DWORD, dPos:DWORD, pBuffer:POINTER
  local dNext:DWORD, dJumps:DWORD, dUsed:DWORD

  mov xsi, pData
  mov xdi, pBuffer
  mov ebx, dPos
  m2z dNext
  m2z dJumps
  m2z dUsed
  .while TRUE
    xor eax, eax
    .if ebx >= dSize
      ret
    .endif
    movzx ecx, BYTE ptr [xsi + xbx]
    inc ebx
    .break .if ecx == 0
    .if ecx >= 0C0h                                     ;Continues at an other place
      .if ebx >= dSize
        ret
      .endif
      and ecx, 3Fh
      shl ecx, 8
      movzx edx, BYTE ptr [xsi + xbx]
      or ecx, edx
      inc ebx
      .if dNext == 0
        mov dNext, ebx
      .endif
      mov ebx, ecx
      inc dJumps
      .if dJumps > 16                                   ;A circle
        ret
      .endif
    .elseif ecx > 63
      ret
    .else
      lea edx, [ebx + ecx]
      .if edx > dSize
        ret
      .endif
      mov edx, dUsed
      add edx, ecx
      .if edx > 250
        ret
      .endif
      mov edx, dUsed
      .if edx != 0
        mov BYTE ptr [xdi + xdx], "."
        inc edx
      .endif
      .while ecx != 0
        mov al, [xsi + xbx]
        .if al >= "A" && al <= "Z"
          add al, 32
        .endif
        mov [xdi + xdx], al
        inc edx
        inc ebx
        dec ecx
      .endw
      mov dUsed, edx
    .endif
  .endw
  mov edx, dUsed
  mov BYTE ptr [xdi + xdx], 0
  mov eax, dNext
  .if eax == 0
    mov eax, ebx
  .endif
  ret
CaDnsName endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaDnsText
; Purpose:    Copy a value of a TXT record.
; Arguments:  Arg1: -> UTF-8 text.
;             Arg2: BYTEs.
;             Arg3: -> Buffer.
;             Arg4: Characters.
; Return:     Nothing. Control characters and "|" are replaced, damaged UTF-8 becomes U+FFFD. A text
;             that is too long is cut.

CaDnsText proc uses xbx pText:POINTER, dBytes:DWORD, pBuffer:PSTRING, dChars:DWORD
  local cText[256]:CHR                                  ;dBytes is never larger than 255

  xor eax, eax
  .if dBytes != 0
    invoke MultiByteToWideChar, CP_UTF8, 0, pText, dBytes, addr cText, 255
  .endif
  mov ecx, dChars
  dec ecx
  .if eax > ecx
    mov eax, ecx
    movzx edx, cText[xax*sizeof(CHR) - sizeof(CHR)]
    and edx, 0FC00h
    .if edx == 0D800h                                   ;First half of a character
      dec eax
    .endif
  .endif
  m2z cText[xax*sizeof(CHR)]
  lea xbx, cText
  .while CHR ptr [xbx] != 0
    .if CHR ptr [xbx] < 20h || CHR ptr [xbx] == "|"
      mov CHR ptr [xbx], " "
    .endif
    add xbx, sizeof(CHR)
  .endw
  invoke StrCopy, pBuffer, addr cText
  ret
CaDnsText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaDnsParse
; Purpose:    Read the answer of a Cast device.
; Arguments:  Arg1: -> Message.
;             Arg2: Its size.
;             Arg3: Address of the sender, network order.
;             Arg4: -> CAST_DEVICE.
; Return:     eax = TRUE if it is a Cast device.

CaDnsParse proc uses xbx xdi xsi pData:POINTER, dSize:DWORD, dSender:DWORD, pDevice:PCAST_DEVICE
  local bName[256]:BYTE, dLeft:DWORD, dEnd:DWORD, dType:DWORD, dCast:DWORD, dQuestions:DWORD
  local pValue:POINTER, dValue:DWORD

  mov xdi, pDevice
  assume xdi:ptr CAST_DEVICE
  invoke MemZero, xdi, sizeof(CAST_DEVICE)
  m2m [xdi].dAddr, dSender, eax
  mov [xdi].dPort, CAST_PORT
  mov [xdi].dFound, TRUE
  m2z dCast
  mov xsi, pData
  .if dSize < 12
    jmp @@Bad
  .endif
  movzx eax, WORD ptr [xsi + 4]
  xchg al, ah
  mov dQuestions, eax
  movzx eax, WORD ptr [xsi + 6]
  xchg al, ah
  mov dLeft, eax
  movzx eax, WORD ptr [xsi + 8]
  xchg al, ah
  add dLeft, eax
  movzx eax, WORD ptr [xsi + 10]
  xchg al, ah
  add dLeft, eax
  mov ebx, 12                                           ;ebx = position
  .while dQuestions != 0
    invoke CaDnsName, xsi, dSize, ebx, addr bName
    test eax, eax
    jz @@Bad
    lea ebx, [eax + 4]
    dec dQuestions
  .endw
  .while dLeft != 0
    invoke CaDnsName, xsi, dSize, ebx, addr bName
    test eax, eax
    jz @@Bad
    mov ebx, eax
    add eax, 10
    cmp eax, dSize
    ja @@Bad
    movzx ecx, WORD ptr [xsi + xbx]
    xchg cl, ch
    mov dType, ecx
    movzx ecx, WORD ptr [xsi + xbx + 8]
    xchg cl, ch
    mov ebx, eax
    add eax, ecx
    cmp eax, dSize
    ja @@Bad
    mov dEnd, eax
    .if dType == 1 && ecx == 4                          ;A: a router may have passed on the answer
      invoke CaIsLocal, DWORD ptr [xsi + xbx]
      .if eax != FALSE
        m2m [xdi].dAddr, DWORD ptr [xsi + xbx], eax
      .endif
    .else
      invoke StrPosA, addr bName, offset szCaService
      .if xax != NULL
        mov dCast, TRUE
        mov eax, dEnd
        sub eax, ebx
        .if dType == 33 && eax >= 6                     ;SRV
          movzx eax, WORD ptr [xsi + xbx + 4]
          xchg al, ah
          mov [xdi].dPort, eax
        .elseif dType == 16                             ;TXT
          .while ebx < dEnd
            movzx ecx, BYTE ptr [xsi + xbx]
            inc ebx
            lea edx, [ebx + ecx]
            cmp edx, dEnd
            ja @@Bad
            .if ecx > 3 && BYTE ptr [xsi + xbx + 2] == "="
              mov ax, [xsi + xbx]
              lea xdx, [xsi + xbx + 3]
              sub ecx, 3
              mov dValue, ecx
              mov pValue, xdx
              .if ax == "i" + 256*"d"
                invoke CaDnsText, pValue, dValue, addr [xdi].cID, MAX_CAST_ID
              .elseif ax == "f" + 256*"n"
                invoke CaDnsText, pValue, dValue, addr [xdi].cName, MAX_CAST_NAME
              .endif
            .endif
            movzx ecx, BYTE ptr [xsi + xbx - 1]
            add ebx, ecx
          .endw
        .endif
      .endif
    .endif
    mov ebx, dEnd
    dec dLeft
  .endw
  .if dCast != FALSE && [xdi].cID[0] != 0 && [xdi].dPort != 0
    .if [xdi].cName[0] == 0
      invoke StrCopy, addr [xdi].cName, $OfsCStr("Cast device")
    .endif
    mov eax, TRUE
    ret
  .endif
@@Bad:
  assume xdi:NOTHING
  xor eax, eax
  ret
CaDnsParse endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaSearch
; Purpose:    Look for Cast devices in the local networks.
; Arguments:  Arg1: -> CAST_SEARCH, receives the devices.
;             Arg2: -> ID: stop when this device is found. NULL = find all.
;             Arg3: -> DWORD: stop when it is not 0. NULL is allowed.
; Return:     Nothing.

CaSearch proc uses xbx xdi xsi pResult:PCAST_SEARCH, pWanted:PSTRING, pCancel:POINTER
  local Data:WSADATA, hSocket:POINTER, dStart:DWORD, dNext:DWORD, dSize:DWORD, dValue:DWORD
  local Addr_:sockaddr_in, From:sockaddr_in, Device:CAST_DEVICE, pBuffer:POINTER, pTable:POINTER

  mov xsi, pResult
  m2z [xsi].CAST_SEARCH.dCount
  invoke WSAStartup, 202h, addr Data
  .if eax != 0
    ret
  .endif
  MemAlloc 4096 + CAST_ROWS*sizeof(IPADDR_ROW) + 8
  mov pBuffer, xax
  .if xax == NULL
    jmp @@Exit
  .endif
  add xax, 4096
  mov pTable, xax
  mov dSize, CAST_ROWS*sizeof(IPADDR_ROW) + 8
  invoke GetIpAddrTable, pTable, addr dSize, FALSE
  .if eax != NO_ERROR
    mov xcx, pTable
    m2z DWORD ptr [xcx]
  .endif
  invoke socket, AF_INET, SOCK_DGRAM, 0
  mov hSocket, xax
  .if xax == INVALID_SOCKET
    jmp @@Free
  .endif
  invoke MemZero, addr Addr_, sizeof(Addr_)
  mov Addr_.sin_family, AF_INET
  invoke bind, hSocket, addr Addr_, sizeof(Addr_)
  mov dValue, 255
  invoke setsockopt, hSocket, 0, IP_MULTICAST_TTL, addr dValue, sizeof(DWORD)
  mov dValue, 1
  invoke ioctlsocket, hSocket, FIONBIO, addr dValue
  mov DWORD ptr Addr_.sin_addr, CAST_MDNS_ADDR
  mov Addr_.sin_port, CAST_MDNS_PORT
  mov dStart, $32($invoke(GetTickCount))
  m2z dNext

  .while TRUE
    mov xcx, pCancel
    .break .if xcx != NULL && DWORD ptr [xcx] != 0
    invoke GetTickCount
    sub eax, dStart
    .break .if eax >= CAST_SEARCH_TIME
    .if eax >= dNext
      add dNext, 1000
      ;Ask in all networks
      mov xdi, pTable
      mov ebx, [xdi]
      add xdi, sizeof(DWORD)
      .while ebx != 0
        .if [xdi].IPADDR_ROW.dAddr != 0 && [xdi].IPADDR_ROW.dAddr != 0100007Fh
          invoke setsockopt, hSocket, 0, IP_MULTICAST_IF, addr [xdi].IPADDR_ROW.dAddr, sizeof(DWORD)
          invoke sendto, hSocket, offset bCaQuery, CAQUERY_BYTES, 0, addr Addr_, sizeof(Addr_)
        .endif
        add xdi, sizeof(IPADDR_ROW)
        dec ebx
      .endw
    .endif
    .while TRUE
      mov dSize, sizeof(From)
      invoke recvfrom, hSocket, pBuffer, 4096, 0, addr From, addr dSize
      .break .if SDWORD ptr eax <= 0
      mov ebx, eax
      invoke CaDnsParse, pBuffer, ebx, DWORD ptr From.sin_addr, addr Device
      .if eax != FALSE
        invoke CaIsLocal, Device.dAddr
      .endif
      .if eax != FALSE
        lea xdi, [xsi].CAST_SEARCH.Items
        xor ebx, ebx
        .while ebx < [xsi].CAST_SEARCH.dCount
          invoke StrComp, addr [xdi].CAST_DEVICE.cID, addr Device.cID
          .break .if eax == 0
          add xdi, sizeof(CAST_DEVICE)
          inc ebx
        .endw
        .if ebx < CAST_MAX_DEVICES
          .if ebx == [xsi].CAST_SEARCH.dCount
            inc [xsi].CAST_SEARCH.dCount
          .endif
          invoke MemClone, xdi, addr Device, sizeof(CAST_DEVICE)
        .endif
        .if pWanted != NULL
          invoke StrComp, addr Device.cID, pWanted
          .if eax == 0
            jmp @@Close
          .endif
        .endif
      .endif
    .endw
    invoke Sleep, 25
  .endw
@@Close:
  invoke closesocket, hSocket
@@Free:
  MemFree pBuffer
@@Exit:
  invoke WSACleanup
  ret
CaSearch endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaSearchThread
; Purpose:    Worker thread of RadioCast.Search.
; Arguments:  Arg1: -> CAST_SEARCH. It is posted to the window or released.
; Return:     eax = 0.

CaSearchThread proc uses xsi pResult:PCAST_SEARCH
  mov xsi, pResult
  invoke CaSearch, xsi, NULL, NULL
  invoke PostMessage, [xsi].CAST_SEARCH.hNotify, WM_CAST_FOUND, 0, xsi
  .if eax == 0
    MemFree xsi
  .endif
  xor eax, eax
  ret
CaSearchThread endp

; ==================================================================================================
;    Test of a station: the device needs the content type
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CaEndsWith
; Purpose:    Check the file type of an address. The part behind "?" is ignored.
; Arguments:  Arg1: -> Address.
;             Arg2: -> Extension, for example ".m3u8".
; Return:     eax = TRUE or FALSE.

CaEndsWith proc uses xbx xdi pURL:PSTRING, pEnd:PSTRING
  mov xbx, pURL
  .while CHR ptr [xbx] != 0 && CHR ptr [xbx] != "?" && CHR ptr [xbx] != "#"
    add xbx, sizeof(CHR)
  .endw
  sub xbx, pURL
  shr xbx, 1                                            ;ebx = characters
  mov edi, $32($invoke(StrLength, pEnd))
  xor eax, eax
  .if ebx > edi
    sub ebx, edi
    mov xcx, pURL
    lea xcx, [xcx + sizeof(CHR)*xbx]
    invoke StrCIComp, xcx, pEnd, edi
    .if eax == 0
      inc eax
    .else
      xor eax, eax
    .endif
  .endif
  ret
CaEndsWith endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaOpen
; Purpose:    Request an address. The sound itself is not downloaded, only the begin of a playlist.
; Arguments:  Arg1: -> CAST_CHECK. cBase receives the final address, cText the playlist, dError the
;                  result.
;             Arg2: -> Address.
;             Arg3: -> Buffer for the content type, 40 characters, or NULL.
; Return:     eax = TRUE if the server has answered with success.

CaOpen proc uses xbx xdi xsi pCheck:PCAST_CHECK, pURL:PSTRING, pType:PSTRING
  local Parts:CAST_URL, cHost[256]:CHR, dStatus:DWORD, dSize:DWORD, dRead:DWORD, dSecure:DWORD
  local hSession:HINTERNET, hConnect:HINTERNET, hRequest:HINTERNET, cType[128]:CHR

  mov xsi, pCheck
  assume xsi:ptr CAST_CHECK
  xor eax, eax
  mov hConnect, xax
  mov hRequest, xax
  m2z [xsi].cText[0]
  mov [xsi].dError, BASS_ERROR_ILLPARAM
  xor edi, edi                                          ;edi = result
  invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0
  .if xax == NULL
    invoke WinHttpOpen, $OfsCStr(FINDER_AGENT), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0
  .endif
  mov hSession, xax
  .if xax == NULL
    ret
  .endif
  invoke WinHttpSetTimeouts, hSession, 6000, 6000, 6000, 8000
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
  mov xbx, Parts.lpszUrlPath                            ;-> Path and all that follows
  .if xbx == NULL
    lea xbx, $OfsCStr("/")
  .endif
  invoke WinHttpOpenRequest, hConnect, $OfsCStr("GET"), xbx, NULL, NULL, NULL, dSecure
  mov hRequest, xax
  .if xax == NULL
    jmp @@Failed
  .endif
  mov dStatus, 2                                        ;Some stations redirect from https to http
  invoke WinHttpSetOption, hRequest, 88, addr dStatus, sizeof(DWORD)  ;WINHTTP_OPTION_REDIRECT_POLICY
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
  .if dStatus < 200 || dStatus > 299
    mov [xsi].dError, BASS_ERROR_FILEOPEN
    .if dStatus == 401 || dStatus == 403
      mov [xsi].dError, BASS_ERROR_DENIED
    .elseif dStatus == 503                              ;Too many listeners
      mov [xsi].dError, BASS_ERROR_BUSY
    .endif
    jmp @@Exit
  .endif
  mov dSize, sizeof(CAST_CHECK.cBase) - sizeof(CHR)
  invoke WinHttpQueryOption, hRequest, 34, addr [xsi].cBase, addr dSize  ;WINHTTP_OPTION_URL
  .if eax == FALSE
    invoke StrCCopy, addr [xsi].cBase, pURL, MAX_URL_CHARS - 1
  .endif
  m2z [xsi].cBase[(MAX_URL_CHARS - 1)*sizeof(CHR)]
  mov dSize, sizeof(cType) - sizeof(CHR)
  invoke WinHttpQueryHeaders, hRequest, 1, NULL, addr cType, addr dSize, NULL  ;Content-Type
  .if eax == FALSE
    m2z cType[0]
  .endif
  invoke StrLScan, addr cType, ";"
  .if xax != NULL
    m2z CHR ptr [xax]
  .endif
  invoke StrLRTrim, addr cType, addr cType
  .if pType != NULL
    invoke StrCCopy, pType, addr cType, 39
  .endif

  invoke CaEndsWith, addr [xsi].cBase, $OfsCStr(".m3u8")
  mov ebx, eax
  invoke CaEndsWith, addr [xsi].cBase, $OfsCStr(".m3u")
  or ebx, eax
  invoke CaEndsWith, addr [xsi].cBase, $OfsCStr(".pls")
  or ebx, eax
  invoke StrStrI, addr cType, $OfsCStr("mpegurl")
  or xbx, xax
  invoke StrStrI, addr cType, $OfsCStr("scpls")
  or xbx, xax
  .if xbx != 0                                          ;A playlist: read it
    xor ebx, ebx
    .while ebx < sizeof(CAST_CHECK.bText)
      mov ecx, sizeof(CAST_CHECK.bText)
      sub ecx, ebx
      mov dSize, ecx
      invoke WinHttpReadData, hRequest, addr [xsi].bText[xbx], dSize, addr dRead
      .break .if eax == FALSE || dRead == 0
      add ebx, dRead
    .endw
    .if ebx != 0
      invoke MultiByteToWideChar, CP_UTF8, 0, addr [xsi].bText, ebx, addr [xsi].cText, 8192
      mov ecx, eax
      m2z [xsi].cText[xcx*sizeof(CHR)]
    .endif
  .endif
  mov [xsi].dError, BASS_OK
  mov edi, TRUE
  jmp @@Exit

@@Failed:
  invoke GetLastError
  mov [xsi].dError, BASS_ERROR_FILEOPEN
  .if eax == 12002                                      ;ERROR_WINHTTP_TIMEOUT
    mov [xsi].dError, BASS_ERROR_TIMEOUT
  .elseif eax == 12175 || eax == 12044                  ;Secure connection
    mov [xsi].dError, BASS_ERROR_SSL
  .elseif eax == 12152                                  ;Old servers without HTTP. BASS knows them
    mov [xsi].dError, CAST_NOFORMAT
  .endif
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
CaOpen endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaPlaylistLine
; Purpose:    Return the first line of an HLS playlist that is an address, as an absolute one.
; Arguments:  Arg1: -> CAST_CHECK with cBase and cText.
;             Arg2: -> Buffer for MAX_URL_CHARS characters.
; Return:     eax = TRUE if found.

CaPlaylistLine proc uses xbx xsi pCheck:PCAST_CHECK, pBuffer:PSTRING
  local dSize:DWORD

  mov xsi, pCheck
  lea xbx, [xsi].CAST_CHECK.cText
  .while CHR ptr [xbx] != 0
    .while CHR ptr [xbx] == 13 || CHR ptr [xbx] == 10 || CHR ptr [xbx] == " "
      add xbx, sizeof(CHR)
    .endw
    .break .if CHR ptr [xbx] == 0
    mov xcx, xbx
    .while CHR ptr [xcx] != 0 && CHR ptr [xcx] != 13 && CHR ptr [xcx] != 10
      add xcx, sizeof(CHR)
    .endw
    .if CHR ptr [xbx] != "#" && CHR ptr [xbx] != 0FEFFh
      m2z CHR ptr [xcx]                                 ;The text is not needed any more
      mov dSize, MAX_URL_CHARS
      invoke UrlCombine, addr [xsi].CAST_CHECK.cBase, xbx, pBuffer, addr dSize, 0
      .if eax == S_OK
        mov eax, TRUE
      .else
        xor eax, eax
      .endif
      ret
    .endif
    mov xbx, xcx
  .endw
  xor eax, eax
  ret
CaPlaylistLine endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaCheck
; Purpose:    Find out the format of a station.
; Arguments:  Arg1: -> CAST_CHECK with Play.cURL.
; Return:     dError, Play.cType, Play.cSegments. Play.cURL if it was a playlist of one station.

CaCheck proc uses xbx xdi xsi pCheck:PCAST_CHECK
  local cURL[MAX_URL_CHARS]:CHR, cType[40]:CHR, dRound:DWORD

  mov xsi, pCheck
  assume xsi:ptr CAST_CHECK
  m2z dRound
  .while dRound < 3
    invoke CaOpen, xsi, addr [xsi].Play.cURL, addr cType
    .if eax == FALSE
      ret
    .endif
    ;HLS
    invoke StrPos, addr [xsi].cText, $OfsCStr("#EXT-X-")
    .if xax != NULL
      invoke StrCopy, addr [xsi].Play.cType, offset szCaHls
      invoke StrPos, addr [xsi].cText, $OfsCStr("#EXT-X-STREAM-INF")
      .if xax != NULL
        invoke CaPlaylistLine, xsi, addr cURL
        .if eax != FALSE
          invoke CaOpen, xsi, addr cURL, NULL
        .endif
        .if eax == FALSE
          ret
        .endif
      .endif
      invoke StrPos, addr [xsi].cText, $OfsCStr("#EXT-X-MAP")
      mov xbx, xax
      invoke CaPlaylistLine, xsi, addr cURL
      .if eax != FALSE
        lea xdi, $OfsCStr("ts_aac")                     ;Only sound
        .if xbx != NULL
          lea xdi, $OfsCStr("fmp4")
        .else
          invoke CaEndsWith, addr cURL, $OfsCStr(".aac")
          .if eax != FALSE
            lea xdi, $OfsCStr("aac")
          .else
            invoke CaEndsWith, addr cURL, $OfsCStr(".mp3")
            .if eax != FALSE
              lea xdi, $OfsCStr("mp3")
            .endif
          .endif
        .endif
        invoke StrCopy, addr [xsi].Play.cSegments, xdi
      .endif
      ret
    .endif
    ;Playlist with the address of the station
    .if [xsi].cText[0] != 0
      invoke StrStrI, addr [xsi].cText, $OfsCStr("http")
      mov xbx, xax
      .if xbx != NULL
        xor edi, edi
        .while CHR ptr [xbx + xdi*sizeof(CHR)] > " " && CHR ptr [xbx + xdi*sizeof(CHR)] != 22h
          inc edi
        .endw
        m2z CHR ptr [xbx + xdi*sizeof(CHR)]
        invoke FdIsURL, xbx
      .else
        xor eax, eax
      .endif
      .if eax == FALSE || edi >= MAX_URL_CHARS
        mov [xsi].dError, BASS_ERROR_FILEFORM
        ret
      .endif
      invoke StrCCopy, addr [xsi].Play.cURL, xbx, MAX_URL_CHARS - 1
      inc dRound
      .continue
    .endif

    lea xdi, $OfsCStr("audio/mpeg")
    invoke StrStrI, addr cType, $OfsCStr("aac")
    mov xbx, xax
    invoke CaEndsWith, addr [xsi].cBase, $OfsCStr(".aac")
    or ebx, eax
    .if xbx != 0
      lea xdi, $OfsCStr("audio/aac")
    .endif
    invoke StrStrI, addr cType, $OfsCStr("ogg")
    .if xax != NULL
      lea xdi, $OfsCStr("audio/ogg")
    .endif
    invoke StrStrI, addr cType, $OfsCStr("flac")
    .if xax != NULL
      lea xdi, $OfsCStr("audio/flac")
    .endif
    invoke StrStrI, addr cType, $OfsCStr("text/")       ;A web page, not a station
    .if xax != NULL
      mov [xsi].dError, BASS_ERROR_FILEFORM
      ret
    .endif
    invoke StrCopy, addr [xsi].Play.cType, xdi
    ret
  .endw
  mov [xsi].dError, BASS_ERROR_FILEFORM
  assume xsi:NOTHING
  ret
CaCheck endp

CaCheckThread proc uses xsi pCheck:PCAST_CHECK
  mov xsi, pCheck
  invoke CaCheck, xsi
  invoke PostMessage, [xsi].CAST_CHECK.hNotify, WM_CAST_CHECKED, 0, xsi
  .if eax == 0
    MemFree xsi
  .endif
  xor eax, eax
  ret
CaCheckThread endp

; ==================================================================================================
;    Connection
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  CaRelease
; Purpose:    Release a job. The last owner frees it.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     Nothing.

CaRelease proc uses xsi pJob:PCAST_JOB
  mov xsi, pJob
  mov eax, -1
  lock xadd [xsi].CAST_JOB.dRefs, eax
  .if eax == 1
    invoke CloseHandle, [xsi].CAST_JOB.hWake
    invoke CloseHandle, [xsi].CAST_JOB.hSockEvent
    invoke DeleteCriticalSection, addr [xsi].CAST_JOB.Lock_
    MemFree xsi
  .endif
  ret
CaRelease endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaNews
; Purpose:    Tell the window the present state.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: CN_xxx.
; Return:     Nothing.

CaNews proc uses xbx xsi pJob:PCAST_JOB, dKind:DWORD
  mov xsi, pJob
  assume xsi:ptr CAST_JOB
  MemAlloc sizeof(CAST_NEWS), MEM_INIT_ZERO
  mov xbx, xax
  .if xbx != NULL
    assume xbx:ptr CAST_NEWS
    m2m [xbx].dSession, [xsi].dSession, eax
    m2m [xbx].dKind, dKind, eax
    m2m [xbx].dRequest, [xsi].Play.dRequest, eax
    m2m [xbx].dPlay, [xsi].dPlay, eax
    mov [xbx].sdLevel, -1
    .if [xsi].dKnown != FALSE
      m2m [xbx].sdLevel, [xsi].sdLevel, eax
    .endif
    .if [xsi].sdTarget != -1 || [xsi].dLevelReq != 0
      mov [xbx].dLevelBusy, TRUE
    .endif
    m2m [xbx].dMuted, [xsi].dMuteWant, eax
    m2m [xbx].dMuteNo, [xsi].dMuteNo, eax
    m2m [xbx].dLevelNo, [xsi].dLevelNo, eax
    m2m [xbx].dFixed, [xsi].dFixed, eax
    m2m [xbx].dAddr, [xsi].Device.dAddr, eax
    m2m [xbx].dPort, [xsi].Device.dPort, eax
    .if [xsi].dIdle == FALSE
      invoke StrCopy, addr [xbx].cApp, addr [xsi].cApp
      invoke StrCopy, addr [xbx].cSession, addr [xsi].cSession
    .endif
    invoke MemClone, addr [xbx].Keep, addr [xsi].Keep, sizeof(CAST_KEEP)
    invoke PostMessage, [xsi].hNotify, WM_CAST_NEWS, 0, xbx
    .if eax == 0
      MemFree xbx
    .endif
    assume xbx:NOTHING
  .endif
  assume xsi:NOTHING
  ret
CaNews endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaClose
; Purpose:    Close the connection.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     Nothing.

CaClose proc uses xsi pJob:PCAST_JOB
  mov xsi, pJob
  assume xsi:ptr CAST_JOB
  .if [xsi].dHasCtx != FALSE
    invoke DeleteSecurityContext, addr [xsi].hCtx
    m2z [xsi].dHasCtx
  .endif
  .if [xsi].dHasCred != FALSE
    invoke FreeCredentialsHandle, addr [xsi].hCred
    m2z [xsi].dHasCred
  .endif
  .if [xsi].hSock != 0
    invoke closesocket, [xsi].hSock
    m2z [xsi].hSock
  .endif
  m2z [xsi].dKnown
  assume xsi:NOTHING
  ret
CaClose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaWait
; Purpose:    Wait for data or a command.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: Longest time in ms.
; Return:     Nothing.

CaWait proc pJob:PCAST_JOB, dTime:DWORD
  local hEvents[2]:HANDLE

  mov xcx, pJob
  m2m hEvents[0], [xcx].CAST_JOB.hWake, xax
  m2m hEvents[sizeof(HANDLE)], [xcx].CAST_JOB.hSockEvent, xax
  invoke WaitForMultipleObjects, 2, addr hEvents, FALSE, dTime
  ret
CaWait endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaRecv
; Purpose:    Receive what is there, without waiting.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = Number of BYTEs, 0 = nothing there, -1 = connection closed.

CaRecv proc uses xbx xsi pJob:PCAST_JOB
  mov xsi, pJob
  assume xsi:ptr CAST_JOB
  mov ebx, [xsi].dIn
  mov ecx, CAST_IN_BYTES
  sub ecx, ebx
  xor eax, eax
  .if ecx != 0                                          ;Otherwise decrypt first
    mov eax, ecx
    invoke recv, [xsi].hSock, addr [xsi].bIn[xbx], eax, 0
    .if SDWORD ptr eax > 0
      add [xsi].dIn, eax
    .elseif eax == 0
      dec eax
    .else
      invoke WSAGetLastError
      .if eax == WSAEWOULDBLOCK
        xor eax, eax
      .else
        mov eax, -1
      .endif
    .endif
  .endif
  assume xsi:NOTHING
  ret
CaRecv endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaSendRaw
; Purpose:    Send BYTEs.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: -> Data.
;             Arg3: Size.
; Return:     eax = TRUE or FALSE.

CaSendRaw proc uses xbx xdi xsi pJob:PCAST_JOB, pData:POINTER, dSize:DWORD
  mov xsi, pJob
  mov xdi, pData
  mov ebx, 30                                           ;3 seconds
  .while dSize != 0
    invoke send, [xsi].CAST_JOB.hSock, xdi, dSize, 0
    .if SDWORD ptr eax > 0
      sub dSize, eax
      mov eax, eax
      add xdi, xax
    .else
      invoke WSAGetLastError
      .if eax != WSAEWOULDBLOCK || ebx == 0
        xor eax, eax
        ret
      .endif
      dec ebx
      invoke Sleep, 100
    .endif
  .endw
  mov eax, TRUE
  ret
CaSendRaw endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaTls
; Purpose:    Make the TLS connection.
; Arguments:  Arg1: -> CAST_JOB with a connected socket.
; Return:     eax = TRUE or FALSE.

CaTls proc uses xbx xdi xsi pJob:PCAST_JOB
  local Cred:SCHANNEL_CRED, qExpiry:QWORD, dAttr:DWORD, dStart:DWORD, Sizes:SecPkgContext_StreamSizes
  local OutBuf:SecBuffer, OutDesc:SecBufferDesc, InBufs[2]:SecBuffer, InDesc:SecBufferDesc
  local pCtx:POINTER, pInput:POINTER, pNewCtx:POINTER

  mov xsi, pJob
  assume xsi:ptr CAST_JOB
  m2z [xsi].dIn
  m2z [xsi].dPlain
  invoke MemZero, addr Cred, sizeof(Cred)
  mov Cred.dwVersion, SCHANNEL_CRED_VERSION
  mov Cred.grbitEnabledProtocols, SP_PROT_TLS1_2_CLIENT
  mov Cred.dwFlags, SCH_CRED_MANUAL_CRED_VALIDATION or SCH_CRED_NO_DEFAULT_CREDS
  invoke AcquireCredentialsHandleW, NULL, $OfsCStrW("Microsoft Unified Security Protocol Provider"), \
                                    SECPKG_CRED_OUTBOUND, NULL, addr Cred, NULL, NULL, \
                                    addr [xsi].hCred, addr qExpiry
  .if eax != SEC_E_OK
    xor eax, eax
    ret
  .endif
  mov [xsi].dHasCred, TRUE
  mov dStart, $32($invoke(GetTickCount))
  m2z pCtx                                              ;First call: no context, no input
  m2z pInput
  lea xax, [xsi].hCtx
  mov pNewCtx, xax

  .while TRUE
    m2z OutBuf.cbBuffer
    mov OutBuf.BufferType, SECBUFFER_TOKEN
    m2z OutBuf.pvBuffer
    mov OutDesc.ulVersion, SECBUFFER_VERSION
    mov OutDesc.cBuffers, 1
    lea xax, OutBuf
    mov OutDesc.pBuffers, xax
    m2m InBufs[0].cbBuffer, [xsi].dIn, eax
    mov InBufs[0].BufferType, SECBUFFER_TOKEN
    lea xax, [xsi].bIn
    mov InBufs[0].pvBuffer, xax
    m2z InBufs[sizeof(SecBuffer)].cbBuffer
    mov InBufs[sizeof(SecBuffer)].BufferType, SECBUFFER_EMPTY
    m2z InBufs[sizeof(SecBuffer)].pvBuffer
    mov InDesc.ulVersion, SECBUFFER_VERSION
    mov InDesc.cBuffers, 2
    lea xax, InBufs
    mov InDesc.pBuffers, xax
    invoke InitializeSecurityContextW, addr [xsi].hCred, pCtx, NULL, CAST_TLS_FLAGS, 0, 0, pInput, 0, \
                                       pNewCtx, addr OutDesc, addr dAttr, addr qExpiry
    mov ebx, eax                                        ;ebx = status
    .if pCtx == NULL && (ebx == SEC_I_CONTINUE_NEEDED || ebx == SEC_E_OK)
      mov [xsi].dHasCtx, TRUE
      lea xax, [xsi].hCtx
      mov pCtx, xax
      lea xax, InDesc
      mov pInput, xax
    .endif
    .if OutBuf.pvBuffer != NULL
      mov edi, TRUE
      .if OutBuf.cbBuffer != 0
        invoke CaSendRaw, xsi, OutBuf.pvBuffer, OutBuf.cbBuffer
        mov edi, eax
      .endif
      invoke FreeContextBuffer, OutBuf.pvBuffer
      .if edi == FALSE
        xor eax, eax
        ret
      .endif
    .endif
    .if ebx == SEC_I_NO_CLIENT_CERT                     ;Continue without one, same input
      mov eax, $32($invoke(GetTickCount))
      sub eax, dStart
      .if eax > 8000
        xor eax, eax
        ret
      .endif
      .continue
    .endif
    .if ebx != SEC_E_INCOMPLETE_MESSAGE
      .if ebx != SEC_E_OK && ebx != SEC_I_CONTINUE_NEEDED
        xor eax, eax
        ret
      .endif
      xor edi, edi
      .if InBufs[sizeof(SecBuffer)].BufferType == SECBUFFER_EXTRA
        mov edi, InBufs[sizeof(SecBuffer)].cbBuffer
        mov ecx, [xsi].dIn
        .if edi > ecx
          xor eax, eax
          ret
        .endif
        sub ecx, edi
        lea xax, [xsi].bIn[xcx]
        .if edi != 0
          invoke MemShift, addr [xsi].bIn, xax, edi
        .endif
      .endif
      mov [xsi].dIn, edi
      .break .if ebx == SEC_E_OK
      .continue .if edi != 0
    .endif
    ;More data are necessary
    .while TRUE
      invoke CaRecv, xsi
      .break .if eax != 0
      invoke GetTickCount
      sub eax, dStart
      .if eax > 8000 || [xsi].dQuit != FALSE && [xsi].Keep.cOwn[0] == 0
        xor eax, eax
        ret
      .endif
      invoke CaWait, xsi, 200
    .endw
    .if eax == -1
      xor eax, eax
      ret
    .endif
  .endw

  invoke QueryContextAttributesW, addr [xsi].hCtx, SECPKG_ATTR_STREAM_SIZES, addr Sizes
  .if eax != SEC_E_OK || Sizes.cbHeader > CAST_OUT_HEAD || Sizes.cbTrailer > 1024
    xor eax, eax
    ret
  .endif
  m2m [xsi].dHead, Sizes.cbHeader, eax
  m2m [xsi].dTrail, Sizes.cbTrailer, eax
  assume xsi:NOTHING
  mov eax, TRUE
  ret
CaTls endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaPut
; Purpose:    Append a text field to a protobuf message.
; Arguments:  Arg1: -> Destination.
;             Arg2: -> End of the buffer.
;             Arg3: Tag.
;             Arg4: -> Text.
; Return:     xax -> Behind the field, NULL = no room.

CaPut proc uses xbx xdi pDest:POINTER, pEnd:POINTER, dTag:DWORD, pText:PSTRING
  mov xdi, pDest
  .if xdi == NULL
    xor eax, eax
    ret
  .endif
  invoke WideCharToMultiByte, CP_UTF8, 0, pText, -1, NULL, 0, NULL, NULL
  dec eax                                               ;Without the ZTC
  mov ebx, eax
  mov xcx, pEnd
  sub xcx, xdi
  lea eax, [ebx + 8]
  .if SDWORD ptr ebx < 0 || SDWORD ptr ecx < eax
    xor eax, eax
    ret
  .endif
  mov eax, dTag
  mov [xdi], al
  inc xdi
  mov eax, ebx
  .while eax > 127
    mov ecx, eax
    or ecx, 80h
    mov [xdi], cl
    inc xdi
    shr eax, 7
  .endw
  mov [xdi], al
  inc xdi
  .if ebx != 0
    invoke StrLength, pText
    invoke WideCharToMultiByte, CP_UTF8, 0, pText, eax, xdi, ebx, NULL, NULL
  .endif
  lea xax, [xdi + xbx]
  ret
CaPut endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaSend
; Purpose:    Send a message to the device.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: -> Destination.
;             Arg3: -> Namespace.
;             Arg4: -> JSON text.
; Return:     eax = TRUE or FALSE.

CaSend proc uses xbx xdi xsi pJob:PCAST_JOB, pTarget:PSTRING, pSpace:PSTRING, pText:PSTRING
  local Bufs[4]:SecBuffer, Desc:SecBufferDesc, pEnd:POINTER, pStart:POINTER

  mov xsi, pJob
  assume xsi:ptr CAST_JOB
  lea xdi, [xsi].bOut[CAST_OUT_HEAD]
  mov pStart, xdi
  lea xax, [xsi].bOut[16000]                            ;One TLS record has up to 16384 BYTEs
  mov pEnd, xax
  mov BYTE ptr [xdi + 4], 8                             ;Version of the protocol: 0
  mov BYTE ptr [xdi + 5], 0
  add xdi, 6
  invoke CaPut, xdi, pEnd, 2*8 + 2, offset szCaSender
  mov xdi, xax
  invoke CaPut, xdi, pEnd, 3*8 + 2, pTarget
  mov xdi, xax
  invoke CaPut, xdi, pEnd, 4*8 + 2, pSpace
  mov xdi, xax
  .if xdi != NULL
    mov BYTE ptr [xdi], 5*8                             ;Kind of the content: text
    mov BYTE ptr [xdi + 1], 0
    add xdi, 2
  .endif
  invoke CaPut, xdi, pEnd, 6*8 + 2, pText
  mov xdi, xax
  .if xdi == NULL
    mov eax, TRUE                                       ;Too long: the connection is not the reason
    ret
  .endif
  mov xbx, pStart
  sub xdi, xbx                                          ;edi = size with the length
  lea eax, [edi - 4]
  bswap eax
  mov [xbx], eax

  mov eax, [xsi].dHead
  mov Bufs[0].cbBuffer, eax
  mov Bufs[0].BufferType, SECBUFFER_STREAM_HEADER
  mov xcx, xbx
  sub xcx, xax
  mov Bufs[0].pvBuffer, xcx
  mov Bufs[1*sizeof(SecBuffer)].cbBuffer, edi
  mov Bufs[1*sizeof(SecBuffer)].BufferType, SECBUFFER_DATA
  mov Bufs[1*sizeof(SecBuffer)].pvBuffer, xbx
  m2m Bufs[2*sizeof(SecBuffer)].cbBuffer, [xsi].dTrail, eax
  mov Bufs[2*sizeof(SecBuffer)].BufferType, SECBUFFER_STREAM_TRAILER
  lea xax, [xbx + xdi]
  mov Bufs[2*sizeof(SecBuffer)].pvBuffer, xax
  m2z Bufs[3*sizeof(SecBuffer)].cbBuffer
  mov Bufs[3*sizeof(SecBuffer)].BufferType, SECBUFFER_EMPTY
  m2z Bufs[3*sizeof(SecBuffer)].pvBuffer
  mov Desc.ulVersion, SECBUFFER_VERSION
  mov Desc.cBuffers, 4
  lea xax, Bufs
  mov Desc.pBuffers, xax
  invoke EncryptMessage, addr [xsi].hCtx, 0, addr Desc, 0
  .if eax != SEC_E_OK
    xor eax, eax
    ret
  .endif
  mov ebx, Bufs[0].cbBuffer
  add ebx, Bufs[1*sizeof(SecBuffer)].cbBuffer
  add ebx, Bufs[2*sizeof(SecBuffer)].cbBuffer
  invoke CaSendRaw, xsi, Bufs[0].pvBuffer, ebx
  assume xsi:NOTHING
  ret
CaSend endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaVar
; Purpose:    Read a number of a protobuf message.
; Arguments:  Arg1: -> Position, is moved. NULL afterwards = not valid.
;             Arg2: -> End of the message.
; Return:     eax = Number. More than 32 bits give 0FFFFFFFFh.

CaVar proc uses xbx xdi ppPos:POINTER, pEnd:POINTER
  mov xdi, ppPos
  mov xdx, [xdi]
  xor eax, eax
  xor ecx, ecx                                          ;Bits read
  .while TRUE
    .if xdx >= pEnd || ecx >= 70
      m2z POINTER ptr [xdi]
      ret
    .endif
    movzx ebx, BYTE ptr [xdx]
    inc xdx
    .if ecx < 28
      and ebx, 7Fh
      shl ebx, cl
      or eax, ebx
    .elseif ebx & 7Fh
      mov eax, -1
    .endif
    add ecx, 7
    .break .if !(BYTE ptr [xdx - 1] & 80h)
  .endw
  mov [xdi], xdx
  ret
CaVar endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaDecode
; Purpose:    Read a message of the device: cSource, cSpace and cText.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: -> Message.
;             Arg3: Its size, up to CAST_MAX_FRAME.
; Return:     eax = TRUE, FALSE = not valid.

CaDecode proc uses xbx xdi xsi pJob:PCAST_JOB, pData:POINTER, dSize:DWORD
  local pPos:POINTER, pEnd:POINTER, dField:DWORD

  mov xsi, pJob
  assume xsi:ptr CAST_JOB
  m2z [xsi].cSource[0]
  m2z [xsi].cSpace[0]
  m2z [xsi].cText[0]
  m2m pPos, pData, xax
  mov ecx, dSize
  add xax, xcx
  mov pEnd, xax
  .while TRUE
    mov xax, pPos
    .break .if xax == pEnd
    invoke CaVar, addr pPos, pEnd
    .if pPos == NULL
      xor eax, eax
      ret
    .endif
    mov ecx, eax
    shr eax, 3
    mov dField, eax
    and ecx, 7
    .if ecx == 0
      invoke CaVar, addr pPos, pEnd
      .if pPos == NULL
        xor eax, eax
        ret
      .endif
    .elseif ecx == 1 || ecx == 5
      mov ebx, 4
      .if ecx == 1
        mov ebx, 8
      .endif
      mov xax, pEnd
      sub xax, pPos
      .if eax < ebx
        xor eax, eax
        ret
      .endif
      add pPos, xbx
    .elseif ecx == 2
      invoke CaVar, addr pPos, pEnd
      mov ebx, eax                                      ;ebx = length
      mov xax, pEnd
      sub xax, pPos
      .if pPos == NULL || eax < ebx
        xor eax, eax
        ret
      .endif
      xor edi, edi
      .if dField == 2
        lea xdi, [xsi].cSource
        mov ecx, lengthof(CAST_JOB.cSource) - 1
      .elseif dField == 4
        lea xdi, [xsi].cSpace
        mov ecx, lengthof(CAST_JOB.cSpace) - 1
      .elseif dField == 6
        lea xdi, [xsi].cText
        mov ecx, CAST_MAX_FRAME
      .endif
      .if xdi != NULL
        m2z CHR ptr [xdi]
        .if ebx != 0
          mov eax, ecx
          invoke MultiByteToWideChar, CP_UTF8, 0, pPos, ebx, xdi, eax
          mov ecx, eax                                  ;0 = too long
          m2z CHR ptr [xdi + sizeof(CHR)*xcx]
        .endif
      .endif
      add pPos, xbx
    .else
      xor eax, eax
      ret
    .endif
  .endw
  assume xsi:NOTHING
  mov eax, TRUE
  ret
CaDecode endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaRequest
; Purpose:    Send a request to the device or to its player.
; Arguments:  Arg1: -> CAST_JOB. The JSON text is in cJson, without the end:
;                  CaRequest appends the request number and "}".
;             Arg2: -> Destination.
;             Arg3: -> Namespace.
; Return:     eax = Request number, 0 = failed.

CaRequest proc uses xsi pJob:PCAST_JOB, pTarget:PSTRING, pSpace:PSTRING
  local cEnd[40]:CHR

  mov xsi, pJob
  inc [xsi].CAST_JOB.dReqNo
  invoke wsprintf, addr cEnd, $OfsCStr(",%crequestId%c:%u}"), 22h, 22h, [xsi].CAST_JOB.dReqNo
  invoke StrCat, addr [xsi].CAST_JOB.cJson, addr cEnd
  invoke CaSend, xsi, pTarget, pSpace, addr [xsi].CAST_JOB.cJson
  .if eax != FALSE
    mov eax, [xsi].CAST_JOB.dReqNo
  .endif
  ret
CaRequest endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaSetText
; Purpose:    Copy a JSON text to cJson. Quotation marks are written as "'".
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: -> Text.
; Return:     Nothing.

CaSetText proc uses xsi pJob:PCAST_JOB, pText:PSTRING
  mov xsi, pJob
  add xsi, offset CAST_JOB.cJson
  invoke StrCopy, xsi, pText
  .while CHR ptr [xsi] != 0
    .if CHR ptr [xsi] == "'"
      mov CHR ptr [xsi], 22h
    .endif
    add xsi, sizeof(CHR)
  .endw
  ret
CaSetText endp

assume xsi:ptr CAST_JOB                                 ;For all the procedures below

; --------------------------------------------------------------------------------------------------
; Procedures: CaJoin, CaLaunch, CaLoad, CaStop, CaSetLevel, CaSetMute
; Purpose:    Requests to the device.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = 0 if the connection has failed.

CaJoin proc uses xsi pJob:PCAST_JOB
  mov xsi, pJob
  invoke StrCopy, addr [xsi].cJoined, addr [xsi].cTransport
  invoke CaSetText, xsi, $OfsCStr("{'type':'CONNECT','origin':{}}")
  invoke CaSend, xsi, addr [xsi].cJoined, offset szCaConnect, addr [xsi].cJson
  .if eax != FALSE
    invoke CaSetText, xsi, $OfsCStr("{'type':'GET_STATUS'")
    invoke CaRequest, xsi, addr [xsi].cJoined, offset szCaMedia
  .endif
  ret
CaJoin endp

CaLaunch proc uses xsi pJob:PCAST_JOB
  mov xsi, pJob
  .if [xsi].dRestore != FALSE                           ;Too late: note the present state again
    m2z [xsi].dRestore
    invoke StrCopy, addr [xsi].Keep.cLevel, addr [xsi].cLevel
    m2m [xsi].Keep.dMuteOld, [xsi].dMuted, eax
  .endif
  mov [xsi].Keep.dUsed, TRUE                            ;cLevel and dMuteOld stay as they are now
  invoke StrCopy, addr [xsi].cBefore, addr [xsi].cSession
  mov [xsi].dPlay, CP_STARTING
  invoke CaSetText, xsi, $OfsCStr("{'type':'LAUNCH','appId':'CC1AD845'")
  invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
  mov [xsi].dLaunchReq, eax
  invoke GetTickCount
  mov [xsi].dLaunchTick, eax
  mov eax, [xsi].dLaunchReq
  ret
CaLaunch endp

CaLoad proc uses xbx xsi pJob:PCAST_JOB
  local cSize[64]:CHR

  mov xsi, pJob
  mov [xsi].dPlay, CP_LOADING
  .if [xsi].dMedia != 0
    m2m [xsi].dOldMedia, [xsi].dMedia, eax
  .endif
  m2z [xsi].dMedia
  m2z [xsi].dMediaSure
  m2z [xsi].dReloadTick
  lea xbx, [xsi].cJson
  invoke CaSetText, xsi, $OfsCStr("{'type':'LOAD','autoplay':true,'media':{'streamType':'LIVE','contentId':'")
  invoke CaCatEscaped, xbx, addr [xsi].Play.cURL
  invoke StrCat, xbx, $OfsCStr(22h, ",", 22h, "contentType", 22h, ":", 22h)
  invoke CaCatEscaped, xbx, addr [xsi].Play.cType
  .if [xsi].Play.cSegments[0] != 0
    invoke StrCat, xbx, $OfsCStr(22h, ",", 22h, "hlsSegmentFormat", 22h, ":", 22h)
    invoke CaCatEscaped, xbx, addr [xsi].Play.cSegments
  .endif
  invoke StrCat, xbx, $OfsCStr(22h, ",", 22h, "metadata", 22h, ":{", 22h, "metadataType", 22h, ":0,", 22h, "title", 22h, ":", 22h)
  .if [xsi].Play.dDetails == FALSE
    invoke CaCatEscaped, xbx, addr [xsi].Play.cTitle
  .else
    lea xax, [xsi].Play.cTitle                          ;"- 0 N - " and others begin with a hyphen
    .while CHR ptr [xax] == "-" || CHR ptr [xax] == " "
      add xax, sizeof(CHR)
    .endw
    .if CHR ptr [xax] == 0
      lea xax, [xsi].Play.cTitle
    .endif
    invoke CaCatEscaped, xbx, xax
    .if [xsi].Play.cSubtitle[0] != 0
      invoke StrCat, xbx, $OfsCStr(22h, ",", 22h, "subtitle", 22h, ":", 22h)
      invoke CaCatEscaped, xbx, addr [xsi].Play.cSubtitle
    .endif
    .if [xsi].Play.cImage[0] != 0
      invoke StrCat, xbx, $OfsCStr(22h, ",", 22h, "images", 22h, ":[{", 22h, "url", 22h, ":", 22h)
      invoke CaCatEscaped, xbx, addr [xsi].Play.cImage
      invoke wsprintf, addr cSize, $OfsCStr(22h, ",", 22h, "width", 22h, ":%u,", 22h, "height", 22h, ":%u}]}},"), \
                       [xsi].Play.dWidth, [xsi].Play.dHeight
      invoke StrCat, xbx, addr cSize
      invoke StrCat, xbx, $OfsCStr(22h, "sessionId", 22h, ":", 22h)
    .endif
  .endif
  .if [xsi].Play.dDetails == FALSE || [xsi].Play.cImage[0] == 0
    invoke StrCat, xbx, $OfsCStr(22h, "}},", 22h, "sessionId", 22h, ":", 22h)
  .endif
  invoke CaCatEscaped, xbx, addr [xsi].Keep.cOwn
  invoke StrCat, xbx, $OfsCStr(22h)
  invoke CaRequest, xsi, addr [xsi].cJoined, offset szCaMedia
  mov [xsi].dLoadReq, eax
  mov [xsi].dLoadId, eax
  invoke GetTickCount
  mov [xsi].dLoadTick, eax
  mov eax, [xsi].dLoadReq
  ret
CaLoad endp

CaStop proc uses xbx xsi pJob:PCAST_JOB
  mov xsi, pJob
  mov [xsi].dStopping, TRUE
  mov [xsi].dStopTick, $32($invoke(GetTickCount))
  m2z [xsi].dLoadReq
  m2z [xsi].dLoadId
  m2z [xsi].dReloadTick
  m2z [xsi].dMedia
  mov [xsi].dPlay, CP_NONE
  lea xbx, [xsi].cJson
  invoke CaSetText, xsi, $OfsCStr("{'type':'STOP','sessionId':'")
  invoke CaCatEscaped, xbx, addr [xsi].Keep.cOwn
  invoke StrCat, xbx, $OfsCStr(22h)
  invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
  ret
CaStop endp

CaSetLevel proc uses xsi pJob:PCAST_JOB, pLevel:PSTRING
  mov xsi, pJob
  mov [xsi].Keep.dUsed, TRUE
  invoke CaSetText, xsi, $OfsCStr("{'type':'SET_VOLUME','volume':{'level':")
  invoke StrCat, addr [xsi].cJson, pLevel
  invoke StrCat, addr [xsi].cJson, $OfsCStr("}")
  invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
  mov [xsi].dLevelReq, eax
  invoke GetTickCount
  mov [xsi].dLevelTick, eax
  mov eax, [xsi].dLevelReq
  ret
CaSetLevel endp

CaSetMute proc uses xsi pJob:PCAST_JOB, dMute:DWORD
  mov xsi, pJob
  mov [xsi].Keep.dUsed, TRUE
  .if dMute != FALSE
    invoke CaSetText, xsi, $OfsCStr("{'type':'SET_VOLUME','volume':{'muted':true}")
  .else
    invoke CaSetText, xsi, $OfsCStr("{'type':'SET_VOLUME','volume':{'muted':false}")
  .endif
  invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
  .if eax != 0
    mov [xsi].sdMuteReq, eax
    m2m [xsi].dMuteSent, dMute, eax
    invoke GetTickCount
    mov [xsi].dMuteTick, eax
    .if dMute != FALSE || [xsi].Keep.dMuteSet == FALSE
      mov [xsi].Keep.dMuteSet, TRUE
      mov eax, dMute                                    ;What Radio has muted gets its sound back. What
      xor eax, TRUE                                     ;  somebody else had muted is muted at the end
      mov [xsi].Keep.dMuted, eax
    .endif
    mov eax, TRUE
  .endif
  ret
CaSetMute endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaMuteNews
; Purpose:    The device has reported if it is muted.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: TRUE = muted.
;             Arg3: Request number of the message.
; Return:     Nothing.

CaMuteNews proc uses xbx xsi pJob:PCAST_JOB, dNow:DWORD, dRequest:DWORD
  mov xsi, pJob
  mov ebx, dNow
  .if [xsi].sdMuteReq == -1                             ;First news after a lost connection
    m2z [xsi].sdMuteReq                                 ;CaMute repeats the request if necessary
  .elseif [xsi].sdMuteReq != 0
    mov eax, dRequest
    .if eax == [xsi].sdMuteReq
      m2z [xsi].sdMuteReq
      .if ebx != [xsi].dMuteSent                        ;Refused
        mov [xsi].dMuteWant, ebx
        m2z [xsi].Keep.dMuteSet
      .endif
    .endif
  .elseif [xsi].dMuteSeen == FALSE
    .if ebx != FALSE && [xsi].Keep.dMuteSet == FALSE
      mov [xsi].dMuteWant, ebx                          ;Somebody has muted it before
    .endif
  .elseif ebx != [xsi].dMuted                           ;Changed with the remote control or a phone
    mov [xsi].dMuteWant, ebx
    m2z [xsi].Keep.dMuteSet
  .endif
  mov [xsi].dMuted, ebx
  mov [xsi].dMuteSeen, TRUE
  .if [xsi].sdMuteReq == 0 && ebx == [xsi].Keep.dMuted
    m2z [xsi].Keep.dMuteSet                             ;As before
  .endif
  ret
CaMuteNews endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaMute
; Purpose:    Mute the device while Radio uses it, and end that when Radio does not play any more.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = 0: connection failed.
; Note:       It is called before the station is loaded, so no sound comes from a muted Radio.

CaMute proc uses xbx xdi xsi pJob:PCAST_JOB
  mov xsi, pJob
  .if [xsi].sdMuteReq == -1 || [xsi].dMuteSeen == FALSE
    mov eax, TRUE
    ret
  .endif
  .if [xsi].sdMuteReq != 0
    invoke GetTickCount
    sub eax, [xsi].dMuteTick
    .if SDWORD ptr eax > 3000                           ;No answer
      m2z [xsi].sdMuteReq
      .if [xsi].Keep.cOwn[0] != 0
        m2m [xsi].dMuteWant, [xsi].dMuted, eax
        invoke CaNews, xsi, CN_STATE
      .endif
    .endif
  .endif
  mov ebx, [xsi].dMuted                                 ;ebx = state that the device has or will have
  .if [xsi].sdMuteReq != 0
    mov ebx, [xsi].dMuteSent
  .endif
  mov edi, ebx                                          ;edi = state that it must have
  .if [xsi].Keep.cOwn[0] != 0 || (([xsi].dPend != FALSE || [xsi].dLaunchReq != 0) && [xsi].dIdle != FALSE)
    invoke GetTickCount
    mov [xsi].dMuteOwn, eax
    mov edi, [xsi].dMuteWant
    mov eax, [xsi].sdTarget
    .if edi == FALSE && eax != -1 && SDWORD ptr eax < [xsi].sdLevel
      mov edi, ebx                                      ;The volume goes down first
    .endif
  .elseif [xsi].Keep.dMuteSet != FALSE && [xsi].Keep.dMuted == FALSE && [xsi].dPend == FALSE && \
          [xsi].dLaunchReq == 0
    invoke GetTickCount                                 ;Radio has muted it and does not play any more.
    sub eax, [xsi].dMuteOwn                             ;  Another station may follow at once
    .if eax > 3000
      xor edi, edi
    .endif
  .endif
  mov eax, TRUE
  .if edi != ebx
    invoke CaSetMute, xsi, edi
  .endif
  ret
CaMute endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaPlayFailed
; Purpose:    The device does not play the station: end the player.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: CN_xxx.
; Return:     Nothing.

CaPlayFailed proc uses xsi pJob:PCAST_JOB, dKind:DWORD
  mov xsi, pJob
  m2z [xsi].dLoadReq
  m2z [xsi].dLaunchReq
  m2z [xsi].dReloadTick
  m2z [xsi].dPend
  mov [xsi].dPlay, CP_NONE
  .if [xsi].Keep.cOwn[0] != 0
    mov [xsi].dStopNow, TRUE
  .endif
  invoke CaNews, xsi, dKind
  ret
CaPlayFailed endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaGiveUp
; Purpose:    An other program has loaded its media into our player session. The session belongs to it
;             now: no STOP. The volume is restored once, see CaRestoreOnce.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     Nothing.

CaGiveUp proc uses xsi pJob:PCAST_JOB
  mov xsi, pJob
  m2z [xsi].Keep.cOwn[0]
  .if [xsi].Keep.dUsed != FALSE && [xsi].dFreshMedia == FALSE
    mov [xsi].dRestore, TRUE                            ;With the next state of the device
    invoke CaSetText, xsi, $OfsCStr("{'type':'GET_STATUS'")
    invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
  .else
    invoke StrCopy, addr [xsi].Keep.cLevel, addr [xsi].cLevel
    m2m [xsi].Keep.dMuteOld, [xsi].dMuted, eax
  .endif
  m2z [xsi].Keep.dUsed
  m2z [xsi].cJoined[0]
  m2z [xsi].dLoadReq
  m2z [xsi].dLoadId
  m2z [xsi].dReloadTick
  m2z [xsi].dMedia
  m2z [xsi].dMediaSure
  m2z [xsi].dPend
  m2z [xsi].dStopNow
  mov [xsi].sdTarget, -1
  mov [xsi].dPlay, CP_NONE
  invoke CaNews, xsi, CN_SHARED
  ret
CaGiveUp endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaRetryLoad
; Purpose:    The stream has ended: load it again after 2 seconds, up to 3 times.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     Nothing.

CaRetryLoad proc uses xsi pJob:PCAST_JOB
  mov xsi, pJob
  .if [xsi].dReloads >= 3
    invoke CaPlayFailed, xsi, CN_NOPLAY
  .elseif [xsi].dReloadTick == 0
    inc [xsi].dReloads
    invoke GetTickCount
    or eax, 1
    mov [xsi].dReloadTick, eax
    mov [xsi].dPlay, CP_LOADING
    invoke CaNews, xsi, CN_STATE
  .endif
  ret
CaRetryLoad endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaRestoreOnce
; Purpose:    An other program has taken over the device: give it back the volume and the sound that it
;             had before Radio. This is done only once, and not if somebody else has changed the volume.
; Arguments:  Arg1: -> CAST_JOB. Its state is from the takeover or later.
; Return:     Nothing.
; Note:       A device that was muted before Radio is not muted again: the other program wants to be heard.

CaRestoreOnce proc uses xbx xsi pJob:PCAST_JOB
  mov xsi, pJob
  m2z [xsi].dRestore
  xor ebx, ebx                                          ;ebx = TRUE: the level is still ours
  mov eax, [xsi].sdLevel
  .if [xsi].sdMine != -1
    sub eax, [xsi].sdMine
    .if SDWORD ptr eax >= -1 && SDWORD ptr eax <= 1     ;Rounding
      inc ebx
    .elseif [xsi].dLevelReq != 0                        ;Our last step has no answer yet
      mov eax, [xsi].sdLevel
      sub eax, [xsi].sdStep
      .if SDWORD ptr eax >= -3 && SDWORD ptr eax <= 3
        inc ebx
      .endif
    .endif
  .endif
  .if ebx != FALSE && [xsi].dFixed == FALSE && [xsi].Keep.cLevel[0] != 0
    invoke StrComp, addr [xsi].Keep.cLevel, addr [xsi].cLevel
    .if eax != 0 || [xsi].dLevelReq != 0
      invoke CaSetLevel, xsi, addr [xsi].Keep.cLevel
    .endif
  .endif
  .if [xsi].dMuted != FALSE && [xsi].Keep.dMuteOld == FALSE && [xsi].sdMuteReq == 0
    .if ([xsi].Keep.dMuteSet != FALSE && [xsi].Keep.dMuted == FALSE) || (ebx != FALSE && [xsi].dMuteMine != FALSE)
      invoke CaSetMute, xsi, FALSE
      m2z [xsi].Keep.dMuteSet
    .endif
  .endif
  m2z [xsi].Keep.dUsed                                  ;Forget it
  ret
CaRestoreOnce endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaOnReceiver
; Purpose:    Process the state of the device: volume and running application.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: Request number of the message.
; Return:     eax = FALSE if the connection has failed.

CaOnReceiver proc uses xbx xdi xsi pJob:PCAST_JOB, dRequest:DWORD
  local pStatus:PSTRING, pApp:PSTRING, pVolume:PSTRING, dKind:DWORD, cControl[24]:CHR, dHasLevel:DWORD

  mov xsi, pJob
  m2z dHasLevel
  mov dKind, CN_STATE
  mov pStatus, $invoke(CaFind, addr [xsi].cText, $OfsCStr("status"))
  .if xax == NULL || CHR ptr [xax] != "{"
    mov eax, TRUE
    ret
  .endif
  ;Volume
  mov pVolume, $invoke(CaFind, pStatus, $OfsCStr("volume"))
  .if xax == NULL
    invoke CaFind, pStatus, $OfsCStr("applications")
    .if xax == NULL                                     ;No state at all
      mov eax, TRUE
      ret
    .endif
  .endif
  invoke CaFind, pVolume, $OfsCStr("level")
  .if xax != NULL
    mov xbx, xax
    invoke CaPercent, xbx
    .if eax != -1
      mov [xsi].sdLevel, eax
      mov dHasLevel, TRUE
      mov ecx, dRequest
      .if ecx != 0 && ecx == [xsi].dLevelReq
        mov [xsi].sdMine, eax                           ;Our own change
      .endif
      xor ecx, ecx
      .while ecx < 23
        mov ax, [xbx + sizeof(CHR)*xcx]
        .break .if !((ax >= "0" && ax <= "9") || ax == "." || ax == "e" || ax == "E" || ax == "-")
        mov [xsi].cLevel[xcx*sizeof(CHR)], ax
        inc ecx
      .endw
      m2z [xsi].cLevel[xcx*sizeof(CHR)]
    .endif
    invoke CaGetBool, pVolume, $OfsCStr("muted")
    mov ebx, eax
    invoke CaMuteNews, xsi, ebx, dRequest
    invoke CaGetText, pVolume, $OfsCStr("controlType"), addr cControl, lengthof(cControl)
    invoke StrCIComp, addr cControl, $OfsCStr("fixed"), 24
    xor ecx, ecx
    .if eax == 0
      inc ecx
    .endif
    mov [xsi].dFixed, ecx
  .endif
  mov eax, dRequest
  .if eax != 0 && eax == [xsi].dLevelReq
    m2z [xsi].dLevelReq
    mov eax, [xsi].sdLevel
    mov ecx, [xsi].sdTarget
    .if eax == ecx || (eax == [xsi].sdBefore && ecx == [xsi].sdAsked)
      mov [xsi].sdTarget, -1                            ;Reached or refused, and no newer command
    .endif
  .endif

  ;Application
  mov pApp, $invoke(CaFirst, $invoke(CaFind, pStatus, $OfsCStr("applications")))
  invoke CaGetText, pApp, $OfsCStr("appId"), addr [xsi].cAppId, MAX_CAST_NAME
  invoke CaGetText, pApp, $OfsCStr("displayName"), addr [xsi].cApp, MAX_CAST_NAME
  invoke CaGetText, pApp, $OfsCStr("sessionId"), addr [xsi].cSession, MAX_SESSION_CHARS
  invoke CaGetText, pApp, $OfsCStr("transportId"), addr [xsi].cTransport, MAX_SESSION_CHARS
  invoke CaGetBool, pApp, $OfsCStr("isIdleScreen")
  .if [xsi].cSession[0] == 0
    mov eax, TRUE
  .endif
  mov [xsi].dIdle, eax
  mov [xsi].dKnown, TRUE

  .if [xsi].Keep.cOwn[0] != 0
    invoke StrComp, addr [xsi].Keep.cOwn, addr [xsi].cSession
    .if eax != 0                                        ;Not our session any more
      .if [xsi].dStopping == FALSE
        .if [xsi].dPlay != CP_NONE
          mov dKind, CN_TAKEN
          .if [xsi].dIdle != FALSE
            mov dKind, CN_ENDED
          .endif
          m2z [xsi].dPend
        .endif
      .endif
      m2z [xsi].Keep.cOwn[0]
      m2z [xsi].cJoined[0]
      m2z [xsi].dStopping
      m2z [xsi].dLoadReq
      m2z [xsi].dReloadTick
      m2z [xsi].dMedia
      mov [xsi].sdTarget, -1
      .if [xsi].dPend == FALSE
        mov [xsi].dPlay, CP_NONE
      .endif
    .endif
  .endif
  invoke StrComp, addr [xsi].cAppId, offset szCaPlayer
  .if eax == 0 && [xsi].cSession[0] != 0
    xor ebx, ebx
    mov eax, dRequest
    .if [xsi].dLaunchReq != 0 && eax == [xsi].dLaunchReq
      mov ebx, TRUE
    .elseif [xsi].dAdopt != FALSE
      invoke StrComp, addr [xsi].cSession, addr [xsi].cBefore
      .if eax != 0
        mov ebx, TRUE
      .endif
    .endif
    .if ebx != FALSE
      invoke StrCopy, addr [xsi].Keep.cOwn, addr [xsi].cSession
      m2z [xsi].dLaunchReq
      mov [xsi].dPend, TRUE
    .endif
  .endif
  m2z [xsi].dAdopt
  .if [xsi].dIdle == FALSE && [xsi].Keep.cOwn[0] == 0 && [xsi].dLaunchReq == 0
    .if [xsi].Keep.dUsed != FALSE && [xsi].dFresh == FALSE  ;Otherwise it may run for a long time
      mov [xsi].dRestore, TRUE
    .endif
    m2z [xsi].Keep.dUsed                                ;The volume belongs to another app now
  .endif
  .if [xsi].dRestore != FALSE && dHasLevel != FALSE
    invoke CaRestoreOnce, xsi
  .endif
  .if [xsi].Keep.dUsed == FALSE && [xsi].dRestore == FALSE
    invoke StrCopy, addr [xsi].Keep.cLevel, addr [xsi].cLevel
    m2m [xsi].Keep.dMuteOld, [xsi].dMuted, eax
  .endif
  .if [xsi].Keep.cOwn[0] != 0 || ([xsi].Keep.dUsed == FALSE && [xsi].dRestore == FALSE)
    m2m [xsi].sdMine, [xsi].sdLevel, eax
    m2m [xsi].dMuteMine, [xsi].dMuted, eax
  .endif
  m2z [xsi].dFresh
  mov edi, TRUE
  .if [xsi].Keep.cOwn[0] != 0 && [xsi].cJoined[0] == 0 && [xsi].cTransport[0] != 0
    invoke CaJoin, xsi
    mov edi, eax
  .endif
  invoke CaNews, xsi, dKind
  mov eax, edi
  ret
CaOnReceiver endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaOnMedia
; Purpose:    Process the state of the player.
; Arguments:  Arg1: -> CAST_JOB.
;             Arg2: Request number of the message.
; Return:     Nothing.

CaOnMedia proc uses xbx xdi xsi pJob:PCAST_JOB, dRequest:DWORD
  local pItem:PSTRING, cState[16]:CHR, cReason[16]:CHR

  mov xsi, pJob
  mov pItem, $invoke(CaFirst, $invoke(CaFind, addr [xsi].cText, $OfsCStr("status")))
  .if xax == NULL
    ret
  .endif
  mov ebx, $32($invoke(CaGetNumber, pItem, $OfsCStr("mediaSessionId")))
  .if ebx == 0
    ret
  .endif
  mov eax, dRequest
  .if eax != 0 && eax == [xsi].dLoadId                  ;The answer to our last LOAD: this is our media
    mov [xsi].dMedia, ebx
    mov [xsi].dMediaSure, TRUE
  .elseif [xsi].dLoadReq != 0 && [xsi].dMediaSure == FALSE && ebx != [xsi].dOldMedia
    mov [xsi].dMedia, ebx                               ;Probably, see the answer
  .endif
  .if [xsi].dStopping != FALSE
    ret
  .endif
  invoke CaGetText, pItem, $OfsCStr("playerState"), addr cState, lengthof(cState)
  .if ebx == [xsi].dMedia
    m2z [xsi].dFreshMedia
  .else
    .if [xsi].dMediaSure != FALSE && [xsi].dPend == FALSE && ebx != [xsi].dOldMedia
      invoke StrComp, addr cState, $OfsCStr("IDLE")
      .if eax != 0 && cState[0] != 0                    ;An other media plays, and we have not loaded it
        invoke CaGiveUp, xsi
      .endif
    .endif
    ret
  .endif
  invoke CaGetText, pItem, $OfsCStr("idleReason"), addr cReason, lengthof(cReason)
  mov edi, [xsi].dPlay
  invoke StrComp, addr cState, $OfsCStr("PLAYING")
  .if eax == 0
    mov edi, CP_PLAYING
  .endif
  invoke StrComp, addr cState, $OfsCStr("BUFFERING")
  .if eax == 0
    mov edi, CP_BUFFERING
  .endif
  invoke StrComp, addr cState, $OfsCStr("PAUSED")
  .if eax == 0
    mov edi, CP_PAUSED
  .endif
  invoke StrComp, addr cState, $OfsCStr("IDLE")
  .if eax == 0
    invoke StrComp, addr cReason, $OfsCStr("INTERRUPTED")
    .if eax == 0                                        ;By a LOAD. Ours has set dMedia to 0
      invoke GetTickCount
      sub eax, [xsi].dLoadTick
      .if [xsi].dMediaSure != FALSE || SDWORD ptr eax > 5000
        .if [xsi].dPend == FALSE
          invoke CaGiveUp, xsi
        .endif
      .else
        m2z [xsi].dMedia                                ;It was an older one of ours
      .endif
      ret
    .endif
    .if cReason[0] == 0 || [xsi].dReloadTick != 0       ;It is still loading
      ret
    .endif
    m2z [xsi].dLoadReq
    invoke StrComp, addr cReason, $OfsCStr("ERROR")
    mov ebx, eax
    .if eax != 0
      invoke StrComp, addr cReason, $OfsCStr("FINISHED")
    .endif
    .if eax != 0                                        ;CANCELLED
      invoke CaPlayFailed, xsi, CN_ENDED
    .elseif ebx == 0 && [xsi].dPlay == CP_LOADING && [xsi].dReloads == 0
      invoke CaPlayFailed, xsi, CN_NOPLAY               ;It has never played
    .else
      invoke CaRetryLoad, xsi
    .endif
    ret
  .endif
  .if edi >= CP_BUFFERING
    m2z [xsi].dLoadReq
  .endif
  .if edi != [xsi].dPlay
    mov [xsi].dPlay, edi
    mov [xsi].dPlayTick, $32($invoke(GetTickCount))
    invoke CaNews, xsi, CN_STATE
  .endif
  ret
CaOnMedia endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaOnMessage
; Purpose:    Process a message of the device.
; Arguments:  Arg1: -> CAST_JOB with cSource, cSpace and cText.
; Return:     eax = FALSE if the connection has ended.

CaOnMessage proc uses xbx xsi pJob:PCAST_JOB
  local cType[32]:CHR

  mov xsi, pJob
  invoke CaGetText, addr [xsi].cText, $OfsCStr("type"), addr cType, lengthof(cType)
  mov ebx, $32($invoke(CaGetNumber, addr [xsi].cText, $OfsCStr("requestId")))
  invoke StrComp, addr [xsi].cSpace, offset szCaBeat
  .if eax == 0
    invoke StrComp, addr cType, $OfsCStr("PING")
    .if eax == 0
      invoke CaSetText, xsi, $OfsCStr("{'type':'PONG'}")
      invoke CaSend, xsi, offset szCaMain, offset szCaBeat, addr [xsi].cJson
      ret
    .endif
    mov eax, TRUE
    ret
  .endif
  invoke StrComp, addr [xsi].cSpace, offset szCaConnect
  .if eax == 0
    invoke StrComp, addr cType, $OfsCStr("CLOSE")
    .if eax == 0
      invoke StrComp, addr [xsi].cSource, offset szCaMain
      .if eax == 0
        ret                                             ;eax = FALSE
      .endif
      invoke StrComp, addr [xsi].cSource, addr [xsi].cJoined
      .if eax == 0                                      ;The player has ended or has dropped us: ask
        m2z [xsi].cJoined[0]
        invoke CaSetText, xsi, $OfsCStr("{'type':'GET_STATUS'")
        invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
        ret
      .endif
    .endif
    mov eax, TRUE
    ret
  .endif
  invoke StrComp, addr [xsi].cSpace, offset szCaReceiver
  .if eax == 0
    invoke StrComp, addr cType, $OfsCStr("RECEIVER_STATUS")
    .if eax == 0
      invoke CaOnReceiver, xsi, ebx
      ret
    .endif
    invoke StrComp, addr cType, $OfsCStr("LAUNCH_ERROR")
    .if eax == 0 && ebx != 0 && ebx == [xsi].dLaunchReq
      invoke CaPlayFailed, xsi, CN_NOLAUNCH
    .endif
    mov eax, TRUE
    ret
  .endif
  invoke StrComp, addr [xsi].cSpace, offset szCaMedia
  .if eax == 0 && [xsi].cJoined[0] != 0
    invoke StrComp, addr [xsi].cSource, addr [xsi].cJoined
    .if eax == 0
      invoke StrComp, addr cType, $OfsCStr("MEDIA_STATUS")
      .if eax == 0
        invoke CaOnMedia, xsi, ebx
        mov eax, TRUE
        ret
      .endif
      invoke StrComp, addr cType, $OfsCStr("LOAD_CANCELLED")
      .if eax == 0 && ebx != 0 && ebx == [xsi].dLoadId && [xsi].dPend == FALSE
        invoke CaGiveUp, xsi                            ;By a newer LOAD, and it is not from us
      .elseif ebx != 0 && ebx == [xsi].dLoadReq         ;LOAD_FAILED, LOAD_CANCELLED, INVALID_REQUEST
        m2z [xsi].dLoadReq
        .if [xsi].dReloads == 0
          invoke CaPlayFailed, xsi, CN_NOPLAY
        .else
          invoke CaRetryLoad, xsi
        .endif
      .endif
    .endif
  .endif
  mov eax, TRUE
  ret
CaOnMessage endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaPump
; Purpose:    Receive and process all what is there.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = FALSE if the connection has ended or the data are not valid.

CaPump proc uses xbx xdi xsi pJob:PCAST_JOB
  local Bufs[4]:SecBuffer, Desc:SecBufferDesc, dStatus:DWORD, dClosed:DWORD

  mov xsi, pJob
  m2z dClosed
  .while TRUE
    invoke CaRecv, xsi
    .if eax == -1
      mov dClosed, TRUE                                 ;Process what was received before
    .endif
    .while [xsi].dIn != 0
      m2m Bufs[0].cbBuffer, [xsi].dIn, eax
      mov Bufs[0].BufferType, SECBUFFER_DATA
      lea xax, [xsi].bIn
      mov Bufs[0].pvBuffer, xax
      xor ebx, ebx
      .while ebx < 3*sizeof(SecBuffer)
        m2z Bufs[xbx + sizeof(SecBuffer)].cbBuffer
        mov Bufs[xbx + sizeof(SecBuffer)].BufferType, SECBUFFER_EMPTY
        m2z Bufs[xbx + sizeof(SecBuffer)].pvBuffer
        add ebx, sizeof(SecBuffer)
      .endw
      mov Desc.ulVersion, SECBUFFER_VERSION
      mov Desc.cBuffers, 4
      lea xax, Bufs
      mov Desc.pBuffers, xax
      invoke DecryptMessage, addr [xsi].hCtx, addr Desc, 0, NULL
      mov dStatus, eax
      .break .if eax == SEC_E_INCOMPLETE_MESSAGE
      .if eax != SEC_E_OK
        xor eax, eax
        ret
      .endif
      xor ebx, ebx
      .while ebx < 4*sizeof(SecBuffer)                  ;First the data, then the rest is moved
        .if Bufs[xbx].BufferType == SECBUFFER_DATA && Bufs[xbx].cbBuffer != 0
          mov edi, [xsi].dPlain
          mov eax, Bufs[xbx].cbBuffer
          add eax, edi
          .if eax > CAST_PLAIN_BYTES
            xor eax, eax
            ret
          .endif
          mov [xsi].dPlain, eax
          invoke MemClone, addr [xsi].bPlain[xdi], Bufs[xbx].pvBuffer, Bufs[xbx].cbBuffer
        .endif
        add ebx, sizeof(SecBuffer)
      .endw
      xor ebx, ebx
      xor edi, edi
      .while ebx < 4*sizeof(SecBuffer)
        .if Bufs[xbx].BufferType == SECBUFFER_EXTRA && Bufs[xbx].cbBuffer != 0
          mov edi, Bufs[xbx].cbBuffer
          mov ecx, [xsi].dIn
          .if edi > ecx
            xor eax, eax
            ret
          .endif
          sub ecx, edi
          lea xax, [xsi].bIn[xcx]
          invoke MemShift, addr [xsi].bIn, xax, edi
          .break
        .endif
        add ebx, sizeof(SecBuffer)
      .endw
      mov [xsi].dIn, edi

      ;Messages
      xor ebx, ebx                                      ;ebx = position
      .while TRUE
        mov ecx, [xsi].dPlain
        sub ecx, ebx
        .break .if ecx < 4
        mov edi, DWORD ptr [xsi].bPlain[xbx]
        bswap edi                                       ;edi = size of the message
        .if edi > CAST_MAX_FRAME
          xor eax, eax
          ret
        .endif
        sub ecx, 4
        .break .if ecx < edi
        invoke CaDecode, xsi, addr [xsi].bPlain[xbx + 4], edi
        .if eax != FALSE
          mov [xsi].dSeen, $32($invoke(GetTickCount))
          invoke CaOnMessage, xsi
          .if eax == FALSE
            ret
          .endif
        .endif
        lea ebx, [ebx + edi + 4]
      .endw
      .if ebx != 0
        mov edi, [xsi].dPlain
        sub edi, ebx
        .if edi != 0
          invoke MemShift, addr [xsi].bPlain, addr [xsi].bPlain[xbx], edi
        .endif
        mov [xsi].dPlain, edi
      .endif
    .endw
    .if dClosed != FALSE
      xor eax, eax
      ret
    .endif
    invoke CaRecv, xsi                                  ;Continue while data are there
    .break .if eax == 0
    .if eax == -1
      mov dClosed, TRUE
    .endif
  .endw
  mov eax, TRUE
  ret
CaPump endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaConnect
; Purpose:    Connect to the device and ask for its state.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = TRUE or FALSE.

CaConnect proc uses xbx xsi pJob:PCAST_JOB
  local Addr_:sockaddr_in, dStart:DWORD, dValue:DWORD
  local Ready:CAST_FDSET, Failed:CAST_FDSET, dTimes[2]:DWORD

  mov xsi, pJob
  invoke CaIsLocal, [xsi].Device.dAddr
  .if eax == FALSE
    ret
  .endif
  invoke socket, AF_INET, SOCK_STREAM, IPPROTO_TCP
  .if xax == INVALID_SOCKET
    xor eax, eax
    ret
  .endif
  mov [xsi].hSock, xax
  mov dValue, 1
  invoke setsockopt, [xsi].hSock, IPPROTO_TCP, TCP_NODELAY, addr dValue, sizeof(DWORD)
  invoke ResetEvent, [xsi].hSockEvent
  invoke WSAEventSelect, [xsi].hSock, [xsi].hSockEvent, FD_READ or FD_CONNECT or FD_CLOSE
  invoke MemZero, addr Addr_, sizeof(Addr_)
  mov Addr_.sin_family, AF_INET
  m2m DWORD ptr Addr_.sin_addr, [xsi].Device.dAddr, eax
  mov eax, [xsi].Device.dPort
  xchg al, ah
  mov Addr_.sin_port, ax
  mov dStart, $32($invoke(GetTickCount))
  invoke connect, [xsi].hSock, addr Addr_, sizeof(Addr_)
  .while TRUE
    ;getpeername is not usable here: it succeeds while Windows is still connecting
    mov Ready.dCount, 1
    m2m Ready.hSocket, [xsi].hSock, xax
    mov Failed.dCount, 1
    mov Failed.hSocket, xax
    m2z dTimes[0]
    mov dTimes[sizeof(DWORD)], 200000                   ;Microseconds
    invoke select, 0, NULL, addr Ready, addr Failed, addr dTimes
    .break .if SDWORD ptr eax > 0 && Ready.dCount != 0 && Failed.dCount == 0
    mov ebx, eax
    invoke GetTickCount
    sub eax, dStart
    .if ebx != 0 || eax > 5000 || ([xsi].dQuit != FALSE && [xsi].Keep.cOwn[0] == 0)
      invoke CaClose, xsi
      xor eax, eax
      ret
    .endif
  .endw
  invoke CaTls, xsi
  .if eax != FALSE
    invoke CaSetText, xsi, $OfsCStr("{'type':'CONNECT','origin':{}}")
    invoke CaSend, xsi, offset szCaMain, offset szCaConnect, addr [xsi].cJson
  .endif
  .if eax != FALSE
    invoke CaSetText, xsi, $OfsCStr("{'type':'GET_STATUS'")
    invoke CaRequest, xsi, offset szCaMain, offset szCaReceiver
  .endif
  .if eax == FALSE
    invoke CaClose, xsi
    xor eax, eax
    ret
  .endif
  invoke GetTickCount
  mov [xsi].dFresh, TRUE
  mov [xsi].dFreshMedia, TRUE
  m2z [xsi].dRestore
  mov [xsi].dSeen, eax
  mov [xsi].dPing, eax
  mov [xsi].dSince, eax
  mov eax, TRUE
  ret
CaConnect endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaStep
; Purpose:    Do what has to be done now. Is called at least 5 times per second.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = 0: connection failed, 1: continue, 2: the end.

CaStep proc uses xbx xdi xsi pJob:PCAST_JOB
  local dNow:DWORD, cText[24]:CHR

  mov xsi, pJob
  mov dNow, $32($invoke(GetTickCount))

  ;Commands
  invoke EnterCriticalSection, addr [xsi].Lock_
  .if [xsi].dStopCmd != FALSE
    m2z [xsi].dStopCmd
    m2z [xsi].dPend
    m2z [xsi].dReloadTick
    mov [xsi].dStopNow, TRUE
    mov [xsi].dPlay, CP_NONE
  .endif
  .if [xsi].dPlayCmd != FALSE
    m2z [xsi].dPlayCmd
    invoke MemClone, addr [xsi].Play, addr [xsi].PlayCmd, sizeof(CAST_PLAY)
    mov [xsi].dPend, TRUE
    m2z [xsi].dReloads
    m2z [xsi].dReloadTick
    .if [xsi].dLoadReq != 0                             ;The answer to the old request is stale
      m2z [xsi].dLoadReq
    .endif
  .endif
  .if [xsi].sdLevelCmd != -1
    m2m [xsi].sdTarget, [xsi].sdLevelCmd, eax
    m2m [xsi].dLevelNo, [xsi].dLevelCmdNo, eax
    mov [xsi].sdLevelCmd, -1
  .endif
  .if [xsi].sdMuteCmd != -1
    m2m [xsi].dMuteWant, [xsi].sdMuteCmd, eax
    m2m [xsi].dMuteNo, [xsi].dMuteCmdNo, eax
    mov [xsi].sdMuteCmd, -1
  .endif
  mov edi, [xsi].dQuit
  invoke LeaveCriticalSection, addr [xsi].Lock_

  ;Connection alive?
  mov eax, dNow
  sub eax, [xsi].dSeen
  .if eax > 20000
    xor eax, eax
    ret
  .endif
  mov ecx, dNow
  sub ecx, [xsi].dPing
  .if ecx >= 5000
    m2m [xsi].dPing, dNow, eax
    invoke CaSetText, xsi, $OfsCStr("{'type':'PING'}")
    invoke CaSend, xsi, offset szCaMain, offset szCaBeat, addr [xsi].cJson
    .if eax == FALSE
      ret
    .endif
  .endif

  ;The end: stop the own session, then restore the volume
  .if edi != FALSE
    .if [xsi].dQuitStage == 0
      mov [xsi].dQuitStage, 1
      m2m [xsi].dQuitTick, dNow, eax
      m2z [xsi].dPend
      m2z [xsi].dStopping
      mov [xsi].sdTarget, -1
    .endif
    m2z [xsi].dPend
    mov ebx, dNow
    sub ebx, [xsi].dQuitTick                            ;ebx = time in this stage
    .if [xsi].dQuitStage == 1
      .if [xsi].dKnown == FALSE || [xsi].dLaunchReq != 0
        .if ebx < 6000
          mov eax, 1
          ret
        .endif
      .elseif [xsi].Keep.cOwn[0] != 0
        .if [xsi].dStopping == FALSE
          invoke CaStop, xsi
          .if eax != 0
            mov eax, 1
          .endif
          ret
        .endif
        mov eax, dNow
        sub eax, [xsi].dStopTick
        .if eax < 3000
          mov eax, 1
          ret
        .endif
      .endif
      mov [xsi].dQuitStage, 2
      m2m [xsi].dQuitTick, dNow, eax
      xor ebx, ebx                                      ;ebx = TRUE: wait for an answer
      .if [xsi].Keep.dUsed != FALSE && [xsi].dKnown != FALSE && \
          ([xsi].dIdle != FALSE || [xsi].Keep.cOwn[0] != 0)  ;Not while another app plays
        .if [xsi].Keep.cLevel[0] != 0 && [xsi].dFixed == FALSE
          invoke StrComp, addr [xsi].Keep.cLevel, addr [xsi].cLevel
          .if eax != 0 || [xsi].dLevelReq != 0          ;Changed, or the answer is still missing
            invoke CaSetLevel, xsi, addr [xsi].Keep.cLevel
            inc ebx
          .endif
        .endif
        mov ecx, [xsi].dMuted
        .if [xsi].sdMuteReq == -1
          mov ecx, -1
        .elseif [xsi].sdMuteReq != 0
          mov ecx, [xsi].dMuteSent
        .endif
        .if [xsi].dMuteSeen != FALSE && ecx != [xsi].Keep.dMuteOld
          invoke CaSetMute, xsi, [xsi].Keep.dMuteOld
          mov ebx, TRUE
        .elseif [xsi].sdMuteReq != 0
          mov ebx, TRUE                                 ;Already sent
        .endif
      .elseif [xsi].Keep.dMuteSet != FALSE && [xsi].dKnown != FALSE  ;Muted by Radio, then another app came
        mov ecx, [xsi].dMuted
        .if [xsi].sdMuteReq == -1
          mov ecx, -1
        .elseif [xsi].sdMuteReq != 0
          mov ecx, [xsi].dMuteSent
        .endif
        .if ecx != [xsi].Keep.dMuted && ([xsi].Keep.dMuted == FALSE || [xsi].dIdle != FALSE)
          invoke CaSetMute, xsi, [xsi].Keep.dMuted
          mov ebx, TRUE
        .elseif ecx != [xsi].dMuted
          mov ebx, TRUE                                 ;Already sent
        .endif
      .endif
      .if ebx != FALSE
        mov eax, 1
        ret
      .endif
      m2z [xsi].dLevelReq
      m2z [xsi].sdMuteReq
    .endif
    .if ([xsi].dLevelReq != 0 || [xsi].sdMuteReq != 0) && ebx < 1000
      mov eax, 1
      ret
    .endif
    m2z [xsi].Keep.dUsed
    m2z [xsi].Keep.dMuteSet
    invoke CaSetText, xsi, $OfsCStr("{'type':'CLOSE'}")
    invoke CaSend, xsi, offset szCaMain, offset szCaConnect, addr [xsi].cJson
    mov eax, 2
    ret
  .endif

  .if [xsi].dKnown == FALSE
    mov eax, 1
    ret
  .endif

  ;Stop
  .if [xsi].dStopping != FALSE
    mov eax, dNow
    sub eax, [xsi].dStopTick
    .if eax > 5000
      m2z [xsi].dStopping                               ;No answer: allow a second attempt
    .endif
  .endif
  .if [xsi].dStopNow != FALSE && [xsi].dLaunchReq == 0
    m2z [xsi].dStopNow
    .if [xsi].Keep.cOwn[0] != 0 && [xsi].dPend == FALSE
      invoke CaStop, xsi
      .if eax == 0
        ret
      .endif
    .endif
    invoke CaNews, xsi, CN_STATE
  .endif

  invoke CaMute, xsi
  .if eax == 0
    ret
  .endif

  ;Play
  .if [xsi].dPend != FALSE && [xsi].dLaunchReq == 0 && [xsi].dStopping == FALSE
    .if [xsi].Keep.cOwn[0] != 0
      .if [xsi].cJoined[0] != 0
        m2z [xsi].dPend
        invoke CaLoad, xsi
        .if eax == 0
          ret
        .endif
        invoke CaNews, xsi, CN_STATE
      .endif
    .else
      mov ebx, [xsi].dIdle
      .if ebx == FALSE
        invoke StrComp, addr [xsi].Play.cForce, addr [xsi].cSession
        .if eax == 0
          inc ebx
        .endif
      .endif
      .if ebx == FALSE
        m2z [xsi].dPend
        mov [xsi].dPlay, CP_NONE
        invoke CaNews, xsi, CN_BUSY
      .else
        invoke CaLaunch, xsi
        .if eax == 0
          ret
        .endif
        invoke CaNews, xsi, CN_STATE
      .endif
    .endif
  .endif
  .if [xsi].dLaunchReq != 0
    mov eax, dNow
    sub eax, [xsi].dLaunchTick
    .if SDWORD ptr eax > 20000
      invoke CaPlayFailed, xsi, CN_NOLAUNCH
    .endif
  .endif
  .if [xsi].dLoadReq != 0
    mov eax, dNow
    sub eax, [xsi].dLoadTick
    .if SDWORD ptr eax > 25000
      invoke CaPlayFailed, xsi, CN_NOPLAY
    .endif
  .endif
  .if [xsi].dReloadTick != 0
    mov eax, dNow
    sub eax, [xsi].dReloadTick
    .if SDWORD ptr eax > 2000 && [xsi].cJoined[0] != 0
      invoke CaLoad, xsi
      .if eax == 0
        ret
      .endif
    .endif
  .endif
  mov eax, dNow
  sub eax, [xsi].dPlayTick
  .if [xsi].dPlay == CP_BUFFERING && SDWORD ptr eax > 40000
    m2m [xsi].dPlayTick, dNow, ecx
    invoke CaRetryLoad, xsi
  .elseif [xsi].dPlay == CP_PLAYING && SDWORD ptr eax > 60000
    m2z [xsi].dReloads
  .endif

  ;Volume: steps of up to 5 %
  .if [xsi].dLevelReq != 0
    mov eax, dNow
    sub eax, [xsi].dLevelTick
    .if SDWORD ptr eax > 3000
      m2z [xsi].dLevelReq
      mov [xsi].sdTarget, -1
      invoke CaNews, xsi, CN_STATE
    .endif
  .elseif [xsi].sdTarget != -1
    mov eax, dNow
    sub eax, [xsi].dLevelTick
    .if [xsi].dFixed != FALSE || ([xsi].dIdle == FALSE && [xsi].Keep.cOwn[0] == 0) || [xsi].dLaunchReq != 0
      .if [xsi].dLaunchReq == 0
        mov [xsi].sdTarget, -1
        invoke CaNews, xsi, CN_STATE
      .endif
    .elseif SDWORD ptr eax >= 150
      mov ebx, [xsi].sdTarget
      mov ecx, [xsi].sdLevel
      mov [xsi].sdBefore, ecx
      mov [xsi].sdAsked, ebx
      .if ebx == ecx
        mov [xsi].sdTarget, -1
        invoke CaNews, xsi, CN_STATE
      .else
        mov eax, ebx
        sub eax, ecx
        .if SDWORD ptr eax > 5
          lea ebx, [ecx + 5]
        .elseif SDWORD ptr eax < -5
          lea ebx, [ecx - 5]
        .endif
        .if ebx == 100
          invoke StrCopy, addr cText, $OfsCStr("1.0")
        .else
          invoke wsprintf, addr cText, $OfsCStr("0.%02u"), ebx
        .endif
        mov [xsi].sdStep, ebx
        invoke CaSetLevel, xsi, addr cText
        .if eax == 0
          ret
        .endif
      .endif
    .endif
  .endif
  mov eax, 1
  ret
CaStep endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CaThread
; Purpose:    Worker thread of RadioCast.Connect.
; Arguments:  Arg1: -> CAST_JOB.
; Return:     eax = 0.

CaThread proc uses xbx xdi xsi pJob:PCAST_JOB
  local Data:WSADATA, dFails:DWORD, pFound:PCAST_SEARCH, dStart:DWORD, dDelay:DWORD, dDone:DWORD

  mov xsi, pJob
  .if [xsi].hPrev != 0
    invoke WaitForSingleObject, [xsi].hPrev, 20000      ;It still restores the device
    invoke CloseHandle, [xsi].hPrev
    m2z [xsi].hPrev
  .endif
  m2z dFails
  m2z dDone
  invoke WSAStartup, 202h, addr Data
  .if eax == 0
    .while TRUE
      .break .if [xsi].dQuit != FALSE && ([xsi].Keep.cOwn[0] == 0 && [xsi].Keep.dUsed == FALSE && \
              [xsi].Keep.dMuteSet == FALSE || dFails > 1)
      ;The address may have changed
      .if [xsi].Device.dAddr == 0 || dFails == 1 || dFails == 3 || dFails == 7
        MemAlloc sizeof(CAST_SEARCH)
        mov pFound, xax
        .if xax != NULL
          invoke CaSearch, pFound, addr [xsi].Device.cID, addr [xsi].dQuit
          mov xdi, pFound
          mov ebx, [xdi].CAST_SEARCH.dCount
          add xdi, offset CAST_SEARCH.Items
          .while ebx != 0
            invoke StrComp, addr [xdi].CAST_DEVICE.cID, addr [xsi].Device.cID
            .if eax == 0
              m2m [xsi].Device.dAddr, [xdi].CAST_DEVICE.dAddr, eax
              m2m [xsi].Device.dPort, [xdi].CAST_DEVICE.dPort, eax
              .break
            .endif
            add xdi, sizeof(CAST_DEVICE)
            dec ebx
          .endw
          MemFree pFound
        .endif
      .endif
      xor eax, eax
      .if [xsi].Device.dAddr != 0
        invoke CaConnect, xsi
      .endif
      .if eax != FALSE
        .while TRUE
          invoke CaPump, xsi
          mov ebx, eax
          .if ebx != FALSE
            invoke CaStep, xsi
            mov ebx, eax
          .endif
          .break .if ebx != 1
          invoke CaWait, xsi, 100
        .endw
        invoke GetTickCount
        sub eax, [xsi].dSince
        .if eax > 60000 || [xsi].dAwake != FALSE        ;It was a good connection
          m2z dFails
        .endif
        invoke CaClose, xsi
        .if ebx == 2
          mov dDone, TRUE
          .break
        .endif
        ;Continue after the new connection
        m2z [xsi].cJoined[0]
        m2z [xsi].dStopping
        m2z [xsi].dLevelReq
        .if [xsi].sdMuteReq != 0
          mov [xsi].sdMuteReq, -1
        .endif
        mov [xsi].sdTarget, -1
        .if [xsi].dLaunchReq != 0
          m2z [xsi].dLaunchReq
          mov [xsi].dAdopt, TRUE
          mov [xsi].dPend, TRUE
        .elseif [xsi].dLoadReq != 0
          m2z [xsi].dLoadReq
          mov [xsi].dPend, TRUE
        .endif
      .endif
      inc dFails
      xor ebx, ebx                                      ;ebx = TRUE: the PC has just woken up
      .if [xsi].dAwake != FALSE
        invoke GetTickCount
        sub eax, [xsi].dWakeTick
        .if eax < CAST_WAKE_TIME
          inc ebx
        .else
          m2z [xsi].dAwake
        .endif
      .endif
      .break .if ebx == FALSE && (dFails >= 5 || ([xsi].dSince == 0 && dFails >= 2))
      .continue .if [xsi].dQuit != FALSE
      invoke CaNews, xsi, CN_RETRY
      ;Wait 1, 2, 4, 8 seconds. Commands stay in the job
      mov ecx, dFails
      dec ecx
      .if ebx != FALSE && ecx > 2
        mov ecx, 2                                      ;The network comes back at any time
      .endif
      mov eax, 1000
      shl eax, cl
      mov dDelay, eax
      mov dStart, $32($invoke(GetTickCount))
      .while [xsi].dQuit == FALSE
        invoke Sleep, 100
        invoke GetTickCount
        sub eax, dStart
        .break .if eax >= dDelay
      .endw
    .endw
    invoke WSACleanup
  .endif
  .if dDone == FALSE
    mov [xsi].dPlay, CP_NONE
    invoke CaNews, xsi, CN_LOST
  .endif
  invoke CaRelease, xsi
  xor eax, eax
  ret
CaThread endp

assume xsi:NOTHING
