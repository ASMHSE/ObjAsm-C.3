; ==================================================================================================
; Title:      NetComHttpServer_Protocol.inc
; Author:     G. Friedrich
; Version:    See NetComHttpServer.asm
; Purpose:    HTTP/1.1 server protocols for the NetCom engine.
;               - HttpProtocol:  HTTP over plain TCP.
;               - HttpsProtocol: the same protocol over TLS 1.2 / TLS 1.3 (SChannel).
; Notes:      This file does not know the GUI. Everything it shares with the application is in
;             HTTP_SHARED: the application fills in the web folder and the window HANDLE, the
;             protocols update the counters and queue one HTTP_LOG per request.
;
;             How a request is processed:
;               ProcessData     stores the received BYTEs in the receive buffer of the connection.
;               ProcessRequests looks for a complete request (header + body), as often as there is
;                               one. A request can arrive in many parts, and one part can contain
;                               several requests (pipelining).
;               CheckLogin      refuses it, if a login is required and missing or wrong.
;               OnRequest       answers it. Redefine this method to add own addresses.
;               SendPage, SendFile, SendError  queue the response.
;               OnSendQueueLow  everything queued so far was sent: sends the next part of a file
;                               or finishes the response and goes on with the next request.
;             Only one response per connection is in progress at a time, so the responses always
;             leave in the order of the requests, and a slow client never fills the memory.
;
;             NetCom calls these methods with the connection locked: the data of a connection
;             (HTTP_CONN) is never used by two worker threads at the same time.
;             The worker threads have small stacks. Keep local variables below 2 KB.
; ==================================================================================================


HTTP_MAX_HEAD         equ   8*1024                      ;Max. size of a request header
HTTP_MAX_BODY         equ   16*1024                     ;Max. size of a request body
HTTP_MAX_TARGET       equ   1000                        ;Max. characters of a request target (URL)
HTTP_MAX_DISCARD      equ   256*1024                    ;Max. BYTEs ignored after a fatal error
HTTP_MAX_PATH         equ   2048                        ;Characters of a file path incl. ZTC

HTTP_RCV_SIZE         equ   96*1024                     ;Receive buffer per connection
HTTP_RCV_PAUSE        equ   32*1024                     ;More waiting data: pause receiving
HTTP_SND_SIZE         equ   16*1024                     ;Send buffer per connection = 1 TLS record
HTTP_SND_BLOCKS       equ   8                           ;Max. blocks of a file queued at once
HTTP_HEAD_RESERVE     equ   2*1024                      ;Part of the send buffer for the header
HTTP_MAX_PAGE         equ   HTTP_SND_SIZE - HTTP_HEAD_RESERVE ;Max. size of a generated page
HTTP_MAX_CONN         equ   256                         ;Max. open connections per port
HTTP_MAX_WAIT         equ   60*1000                     ;Max. time for a request to arrive [ms]
HTTP_IOJOB_SIZE       equ   17*1024                     ;IOJob buffer: a full TLS record fits

HTTP_METHOD_OTHER     equ   0
HTTP_METHOD_GET       equ   1
HTTP_METHOD_HEAD      equ   2
HTTP_METHOD_POST      equ   3

HTTP_PROTO_HTTP       equ   0                           ;Values of HTTP_LOG.dProto
HTTP_PROTO_TLS        equ   1                           ;TLS, version not known (yet)
HTTP_PROTO_TLS12      equ   2
HTTP_PROTO_TLS13      equ   3

WM_APP_LOG            equ   WM_APP + 1                  ;Wake-up: entries are queued in HTTP_SHARED
HTTP_LOG_MAX          equ   2000                        ;Max. queued entries, more are dropped
HTTP_LOG_CLI_LEN      equ   32                          ;CHRs incl. ZTC
HTTP_LOG_REQ_LEN      equ   200                         ;CHRs incl. ZTC

HTTP_LOG struct                                         ;One request, for the activity log
  pNext               POINTER     ?                     ;-> next (older) queued entry
  Time                SYSTEMTIME  <>                    ;Local time of the request
  dProto              DWORD       ?                     ;HTTP_PROTO_xxx
  dStatus             DWORD       ?                     ;HTTP status code, 0 = no response
  bAborted            DWORD       ?                     ;The response was not sent completely
  dDuration           DWORD       ?                     ;Request complete -> response sent [ms]
  qSize               QWORD       ?                     ;BYTEs of the response, header included
  cClient             CHR         HTTP_LOG_CLI_LEN dup(?) ;"a.b.c.d:port"
  cRequest            CHR         HTTP_LOG_REQ_LEN dup(?) ;Method and target, e.g. "GET /time"
HTTP_LOG ends

HTTP_SHARED struct                                      ;Shared by the application and the protocols
  hWnd                HWND        ?                     ;Receives WM_APP_LOG
  pEngine             POINTER     ?                     ;-> NetComEngine, for /status
  qStartTick          QWORD       ?                     ;GetTickCount64 when the server was started
  pCertName           POINTER     ?                     ;-> host name of the certificate, NULL = test
  dConnHttp           DWORD       ?                     ;Open HTTP connections
  dConnHttps          DWORD       ?                     ;Open HTTPS connections
  dRequests           DWORD       ?                     ;All requests
  dRequestsOK         DWORD       ?                     ;Answered with a status below 400
  dRequestsFailed     DWORD       ?                     ;All others
  LogCS               CRITICAL_SECTION <>               ;Guards pLogHead and dLogCount
  pLogHead            POINTER     ?                     ;Queued HTTP_LOGs, newest first
  dLogCount           DWORD       ?
  Login               HTTP_LOGIN  <>                    ;See LoginSet
  dRootLen            DWORD       ?                     ;Characters of wRoot
  wRoot               CHRW        HTTP_MAX_PATH dup(?)  ;Web folder "\\?\C:\...", see HttpSetRoot
HTTP_SHARED ends
PHTTP_SHARED typedef ptr HTTP_SHARED

HTTP_CONN struct                                        ;Protocol data of a connection
  ;Receive buffer
  pRcvBuf             POINTER     ?                     ;HTTP_RCV_SIZE BYTEs
  dRcvUsed            DWORD       ?
  dWaitTick           DWORD       ?                     ;The next request began to arrive
  ;Current request. The pointers refer to the receive buffer and are valid in OnRequest
  dHeadSize           DWORD       ?                     ;0 = header not complete
  dBodySize           DWORD       ?
  dMethod             DWORD       ?                     ;HTTP_METHOD_xxx
  pPath               POINTER     ?                     ;-> path, still percent-encoded
  pQuery              POINTER     ?                     ;-> text after the '?' or NULL
  pContentType        POINTER     ?                     ;-> value of Content-Type or NULL
  pAuthorization      POINTER     ?                     ;-> value of Authorization or NULL
  bKeepAlive          DWORD       ?                     ;Keep the connection for more requests
  bExpect             DWORD       ?                     ;The client waits for "100 Continue"
  ;Current response
  pSndBuf             POINTER     ?                     ;HTTP_SND_SIZE BYTEs
  bBusy               DWORD       ?                     ;Response in progress
  hFile               HANDLE      ?                     ;File being sent or 0
  qFileLeft           QWORD       ?                     ;BYTEs of the file not queued yet
  ;Connection
  bCounted            DWORD       ?                     ;Counted as open connection
  bPeerClosed         DWORD       ?                     ;The client sends no more requests
  bClosing            DWORD       ?                     ;No more requests are processed
  bLinger             DWORD       ?                     ;Unread data: don't close at once
  dDiscarded          DWORD       ?                     ;BYTEs ignored since bClosing
  dProto              DWORD       ?                     ;HTTP_PROTO_xxx
  ;Activity log
  pLog                POINTER     ?                     ;Entry of the current request or NULL
  dStartTick          DWORD       ?
HTTP_CONN ends

HTTP_PATHS struct                                       ;Work area of SendFile (heap)
  cPath               CHRA        HTTP_MAX_TARGET + 16 dup(?) ;Decoded path, UTF-8
  wFile               CHRW        HTTP_MAX_PATH dup(?)
  wFinal              CHRW        HTTP_MAX_PATH dup(?)
HTTP_PATHS ends


; --------------------------------------------------------------------------------------------------
; Object:     HttpProtocol
; Purpose:    HTTP/1.1 server protocol. Set pShared before the engine starts listening.

Object HttpProtocol,, NetComProtocol
  RedefineMethod    Allocate,           $ObjPtr(NetComConnection)
  RedefineMethod    IsDataComplete?,    $ObjPtr(NetComConnection), PIOJOB
  RedefineMethod    OnAccepted,         $ObjPtr(NetComConnection)
  RedefineMethod    OnDisconnected,     $ObjPtr(NetComConnection), DWORD, DWORD
  RedefineMethod    OnSendQueueLow,     $ObjPtr(NetComConnection)
  RedefineMethod    ProcessData,        $ObjPtr(NetComConnection), DWORD
  RedefineMethod    Release,            $ObjPtr(NetComConnection)

  VirtualMethod     OnRequest,          $ObjPtr(NetComConnection)

  ;Responses
  StaticMethod      SendError,          $ObjPtr(NetComConnection), DWORD, PSTRINGA
  StaticMethod      SendFile,           $ObjPtr(NetComConnection)
  StaticMethod      SendPage,           $ObjPtr(NetComConnection), DWORD, PSTRINGA, PSTRINGA, DWORD
  StaticMethod      SendResponse,       $ObjPtr(NetComConnection), DWORD, PSTRINGA, PSTRINGA, DWORD, PSTRINGA

  ;Built-in addresses
  StaticMethod      PageForm,           $ObjPtr(NetComConnection)
  StaticMethod      PageStatus,         $ObjPtr(NetComConnection)
  StaticMethod      PageTime,           $ObjPtr(NetComConnection)

  ;Internal
  StaticMethod      AbortConnection,    $ObjPtr(NetComConnection)
  StaticMethod      BuildHead,          $ObjPtr(NetComConnection), DWORD, PSTRINGA, POINTER, PSTRINGA
  StaticMethod      CheckLogin,         $ObjPtr(NetComConnection)
  StaticMethod      CloseConnection,    $ObjPtr(NetComConnection)
  StaticMethod      LogBegin,           $ObjPtr(NetComConnection), PSTRINGA
  StaticMethod      LogEnd,             $ObjPtr(NetComConnection), DWORD
  StaticMethod      ParseHead,          $ObjPtr(NetComConnection)
  StaticMethod      ProcessRequests,    $ObjPtr(NetComConnection)
  StaticMethod      QueueBlock,         $ObjPtr(NetComConnection), DWORD
  StaticMethod      SendBlock,          $ObjPtr(NetComConnection), DWORD

  DefineVariable    pShared,            PHTTP_SHARED,   NULL
  DefineVariable    dDefaultProto,      DWORD,          HTTP_PROTO_HTTP
ObjectEnd


; --------------------------------------------------------------------------------------------------
; Object:     HttpCertProvider
; Purpose:    Finds the certificate for a host name. The names are compared like in a browser: with
;             the "subject alternative names". The subject itself can be empty.

Object HttpCertProvider,, TLS_DefaultServerCertProvider
  RedefineMethod    IsCertUsable,       POINTER

  DefineVariable    pHostName,          PSTRING,        NULL  ;NULL = all names
ObjectEnd


; --------------------------------------------------------------------------------------------------
; Object:     HttpsProtocol
; Purpose:    HttpProtocol over TLS. The certificate comes from the store CurrentUser\MY. If there
;             are several with the right name, the one that is valid longest is used. The store is
;             read again every 10 minutes, so a renewed certificate is used without a restart.

Object HttpsProtocol,, HttpProtocol
  RedefineMethod    Allocate,           $ObjPtr(NetComConnection)
  RedefineMethod    Done
  RedefineMethod    Init,               POINTER
  RedefineMethod    OnConfigureTLS,     $ObjPtr(NetComConnection)
  RedefineMethod    OnHandshakeComplete,$ObjPtr(NetComConnection)
  RedefineMethod    OnHandshakeFailed,  $ObjPtr(NetComConnection), DWORD
  RedefineMethod    Release,            $ObjPtr(NetComConnection)

  StaticMethod      GetCertEnd,         POINTER
  StaticMethod      HasCertificate                      ;Is there a usable certificate?
  StaticMethod      TrustCertificate                      ;Browsers accept it then

  RedefineVariable  dDefaultProto,      HTTP_PROTO_TLS
  DefineVariable    pTLSConfig,         POINTER,        NULL  ;-> TLS_Connection_Config
  DefineVariable    pCertProvider,      POINTER,        NULL  ;-> HttpCertProvider
ObjectEnd


; ==================================================================================================

if IMPLEMENT

.const
  CStr  szHttpCertStore,  "MY"
  CStr  szHttpCertAll,    ""                            ;Is a part of each subject
  %CStr szHttpCertSubject, "&HTTP_CERT_SUBJECT"

  szContinue      db "HTTP/1.1 100 Continue", 13, 10, 13, 10
  CONTINUE_SIZE   equ $ - szContinue

  szMimeHtml      db "text/html; charset=utf-8", 0
  szMimeText      db "text/plain; charset=utf-8", 0
  szMimeJson      db "application/json", 0
  szMimeBinary    db "application/octet-stream", 0

  ;File types: extension, content type, ..., 0
  szMimeTable     db ".html", 0, "text/html; charset=utf-8", 0
                  db ".htm", 0,  "text/html; charset=utf-8", 0
                  db ".css", 0,  "text/css; charset=utf-8", 0
                  db ".js", 0,   "text/javascript; charset=utf-8", 0
                  db ".json", 0, "application/json", 0
                  db ".txt", 0,  "text/plain; charset=utf-8", 0
                  db ".xml", 0,  "text/xml; charset=utf-8", 0
                  db ".png", 0,  "image/png", 0
                  db ".jpg", 0,  "image/jpeg", 0
                  db ".jpeg", 0, "image/jpeg", 0
                  db ".gif", 0,  "image/gif", 0
                  db ".webp", 0, "image/webp", 0
                  db ".svg", 0,  "image/svg+xml", 0
                  db ".ico", 0,  "image/x-icon", 0
                  db ".pdf", 0,  "application/pdf", 0
                  db ".woff2", 0,"font/woff2", 0
                  db ".zip", 0,  "application/zip", 0
                  db ".mp4", 0,  "video/mp4", 0
                  db 0

  szDays          db "Sun", 0, "Mon", 0, "Tue", 0, "Wed", 0, "Thu", 0, "Fri", 0, "Sat", 0
  szMonths        db "Jan", 0, "Feb", 0, "Mar", 0, "Apr", 0, "May", 0, "Jun", 0
                  db "Jul", 0, "Aug", 0, "Sep", 0, "Oct", 0, "Nov", 0, "Dec", 0

  szPageStart     db '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">'
                  db '<meta name="viewport" content="width=device-width">'
                  db '<link rel="stylesheet" href="/style.css"><title>', 0
  szPageBody      db '</title></head><body><main><h1>', 0
  szPageEnd       db '<p><a href="/">Back to the start page</a></p></main></body></html>', 0

  szFormStart     db '</h1><p>The server received these fields:</p><table>', 0
  szFormRow       db '<tr><th>', 0
  szFormCell      db '</th><td>', 0
  szFormRowEnd    db '</td></tr>', 0
  szFormEnd       db '</table>', 0
  szFormCut       db '</table><p>The rest was cut, the page is full.</p>', 0
  szHeadEnd       db '</h1>', 0

  szHeadFormat    db "HTTP/1.1 %u %s", 13, 10
                  db "Date: %s, %02u %s %04u %02u:%02u:%02u GMT", 13, 10
                  db "Server: NetCom", 13, 10
                  db "Content-Type: %s", 13, 10
                  db "X-Content-Type-Options: nosniff", 13, 10
                  db "Cache-Control: no-cache", 13, 10
                  db "Content-Length: ", 0
  szHeadKeep      db 13, 10, "Connection: keep-alive", 13, 10, 0
  szHeadClose     db 13, 10, "Connection: close", 13, 10, 0

  szStatusFormat  db '{"uptime":%u,"connections":{"http":%u,"https":%u},'
                  db '"requests":{"total":%u,"ok":%u,"failed":%u},'
                  db '"bytes":{"received":%u,"sent":%u},"workers":%u}', 0

.code

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $AX_CHR textequ <ax>                                  ;Part of eax that holds a CHR
else
  $AX_CHR textequ <al>
endif

; Appends an ANSI string at xdi and moves xdi to the new end
PutA macro pText:req
  invoke StrECopyA, xdi, pText
  mov xdi, xax
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpReason
; Purpose:    Returns the text of an HTTP status code.
; Arguments:  Arg1: Status code.
; Return:     xax -> ANSI string.

HttpReason proc dStatus:DWORD
  mov eax, dStatus
  .if eax == 200
    lea xax, $CStrA("OK")
  .elseif eax == 301
    lea xax, $CStrA("Moved Permanently")
  .elseif eax == 400
    lea xax, $CStrA("Bad Request")
  .elseif eax == 401
    lea xax, $CStrA("Unauthorized")
  .elseif eax == 403
    lea xax, $CStrA("Forbidden")
  .elseif eax == 404
    lea xax, $CStrA("Not Found")
  .elseif eax == 405
    lea xax, $CStrA("Method Not Allowed")
  .elseif eax == 413
    lea xax, $CStrA("Content Too Large")
  .elseif eax == 414
    lea xax, $CStrA("URI Too Long")
  .elseif eax == 415
    lea xax, $CStrA("Unsupported Media Type")
  .elseif eax == 429
    lea xax, $CStrA("Too Many Requests")
  .elseif eax == 431
    lea xax, $CStrA("Request Header Fields Too Large")
  .elseif eax == 501
    lea xax, $CStrA("Not Implemented")
  .elseif eax == 505
    lea xax, $CStrA("HTTP Version Not Supported")
  .else
    lea xax, $CStrA("Internal Server Error")
  .endif
  ret
HttpReason endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpUptime
; Purpose:    Returns the seconds since the server was started.
; Arguments:  Arg1: -> HTTP_SHARED.
; Return:     eax = Seconds.

HttpUptime proc uses xbx, pShared:PHTTP_SHARED
  mov xbx, pShared
  invoke GetTickCount64                                 ;64 bit: rax, 32 bit: edx:eax
if TARGET_BITNESS eq 64
  mov rdx, rax
  shr rdx, 32
endif
  sub eax, DWORD ptr [xbx].HTTP_SHARED.qStartTick
  sbb edx, DWORD ptr [xbx].HTTP_SHARED.qStartTick[4]
  mov ecx, 1000
  div ecx
  ret
HttpUptime endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpSetRoot
; Purpose:    Sets the web folder. The path is resolved to its final form ("\\?\C:\..."), because
;             SendFile compares it with the final path of each opened file.
; Arguments:  Arg1: -> HTTP_SHARED.
;             Arg2: -> Folder.
; Return:     eax = TRUE if succeeded, FALSE if the folder doesn't exist.

HttpSetRoot proc uses xbx xdi, pShared:PHTTP_SHARED, pFolder:PSTRING
  mov xbx, pShared
  mov [xbx].HTTP_SHARED.dRootLen, 0
  invoke CreateFile, pFolder, FILE_READ_ATTRIBUTES, \
                     FILE_SHARE_READ or FILE_SHARE_WRITE or FILE_SHARE_DELETE, \
                     NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, 0
  .if xax != INVALID_HANDLE_VALUE
    mov xdi, xax
    invoke GetFinalPathNameByHandleW, xdi, addr [xbx].HTTP_SHARED.wRoot, HTTP_MAX_PATH/2, 0
    .if eax < HTTP_MAX_PATH/2                           ;Leave room for the path of the request
      .if eax != 0 && [xbx + 2*xax - 2].HTTP_SHARED.wRoot == '\'  ;Root of a drive
        dec eax
        mov [xbx + 2*xax].HTTP_SHARED.wRoot, 0
      .endif
      mov [xbx].HTTP_SHARED.dRootLen, eax
    .endif
    invoke CloseHandle, xdi
    invoke GetFileAttributesW, addr [xbx].HTTP_SHARED.wRoot
    .if eax == INVALID_FILE_ATTRIBUTES
      mov [xbx].HTTP_SHARED.dRootLen, 0
    .else
      and eax, FILE_ATTRIBUTE_DIRECTORY
      .if eax == 0
        mov [xbx].HTTP_SHARED.dRootLen, 0
      .endif
    .endif
  .endif
  xor eax, eax
  .if [xbx].HTTP_SHARED.dRootLen != 0
    inc eax
  .endif
  ret
HttpSetRoot endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpGetChain
; Purpose:    Returns the chain of IOJobs with the received data: decrypted data if TLS is used.
; Arguments:  Arg1: -> NetComConnection.
; Return:     xax -> SDLL_SENTINEL.

HttpGetChain proc pConnection:$ObjPtr(NetComConnection)
  mov xcx, pConnection
  .if [xcx].$Obj(NetComConnection).pTLSContext != NULL
    lea xax, [xcx].$Obj(NetComConnection).PlaintextChain
  .else
    lea xax, [xcx].$Obj(NetComConnection).RcvIOJobChain
  .endif
  ret
HttpGetChain endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpGetSize
; Purpose:    Returns the number of received BYTEs that were not processed yet.
; Arguments:  Arg1: -> NetComConnection.
; Return:     eax = Number of BYTEs.

HttpGetSize proc uses xbx, pConnection:$ObjPtr(NetComConnection)
  invoke HttpGetChain, pConnection
  mov xbx, pConnection
  mov xcx, [xax].SDLL_SENTINEL.pFirstItem
  xor edx, edx
  .while xcx != xax
    ;The last IOJob of the receive chain is still waiting for data. The chain of the decrypted
    ;data has no such IOJobs, and they are not marked as completed.
    .if [xbx].$Obj(NetComConnection).pTLSContext == NULL
      test [xcx - IOJOB_HEADER_SIZE].IOJOB.wFlags, IOF_JOB_COMPLETED
      .break .if ZERO?
    .endif
    add edx, [xcx - IOJOB_HEADER_SIZE].IOJOB.dBytesConsumed
    mov xcx, [xcx].SDLL_ITEM.pNextItem
  .endw
  mov eax, edx
  ret
HttpGetSize endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpCopyData
; Purpose:    Copies received data into a buffer. It stays in the chain until ProcessData returns.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: -> Destination.
;             Arg3: Number of BYTEs (not more than HttpGetSize returned).
; Return:     Nothing.

HttpCopyData proc uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), pDest:POINTER, dSize:DWORD
  invoke HttpGetChain, pConnection
  mov xbx, [xax].SDLL_SENTINEL.pFirstItem
  mov xdi, pDest
  mov esi, dSize
  .while esi != 0
    mov ecx, [xbx - IOJOB_HEADER_SIZE].IOJOB.dBytesConsumed
    .if ecx > esi
      mov ecx, esi
    .endif
    sub esi, ecx
    mov eax, ecx
    invoke MemClone, xdi, [xbx - IOJOB_HEADER_SIZE].IOJOB.WSABuf.buf, eax
    mov ecx, [xbx - IOJOB_HEADER_SIZE].IOJOB.dBytesConsumed
    add xdi, xcx                                        ;Only relevant if there is more data
    mov xbx, [xbx].SDLL_ITEM.pNextItem
  .endw
  ret
HttpCopyData endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpAnsiToText
; Purpose:    Copies an ANSI string from the network into a string of the application (ANSI or
;             WIDE). Characters that are not printable are replaced by "?".
; Arguments:  Arg1: -> Destination.
;             Arg2: -> ANSI string.
;             Arg3: Size of the destination in characters, including the ZTC.
; Return:     Nothing.

HttpAnsiToText proc pDest:PSTRING, pSource:PSTRINGA, dMaxChars:DWORD
  mov xdx, pSource
  mov xcx, pDest
  .while dMaxChars > 1
    movzx eax, CHRA ptr [xdx]
    .break .if eax == 0
    .if eax < ' ' || eax >= 7Fh
      mov eax, '?'
    .endif
    mov [xcx], $AX_CHR
    inc xdx
    add xcx, sizeof(CHR)
    dec dMaxChars
  .endw
  mov CHR ptr [xcx], 0
  ret
HttpAnsiToText endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpFindHeadEnd
; Purpose:    Searches the empty line that ends a request header.
; Arguments:  Arg1: -> Data.
;             Arg2: Number of BYTEs.
; Return:     eax = Size of the header including the empty line, 0 = not found.

HttpFindHeadEnd proc pData:POINTER, dSize:DWORD
  mov xdx, pData
  mov ecx, dSize
  xor eax, eax
  .while ecx >= 4
    .if DWORD ptr [xdx] == 0A0D0A0Dh                    ;CR LF CR LF
      add xdx, 4
      sub xdx, pData
      mov eax, edx
      .break
    .endif
    inc xdx
    dec ecx
  .endw
  ret
HttpFindHeadEnd endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpHasToken
; Purpose:    Checks if a comma separated list (e.g. "keep-alive, Upgrade") contains a token.
; Arguments:  Arg1: -> ANSI list.
;             Arg2: -> ANSI token, lower case.
; Return:     eax = TRUE or FALSE.

HttpHasToken proc uses xbx xsi, pList:PSTRINGA, pToken:PSTRINGA
  mov xsi, pList
  .while TRUE
    .while CHRA ptr [xsi] == ' ' || CHRA ptr [xsi] == ',' || CHRA ptr [xsi] == 9
      inc xsi
    .endw
    .break .if CHRA ptr [xsi] == 0
    mov xbx, pToken
    .while CHRA ptr [xbx] != 0
      mov al, [xsi]
      .if al >= 'A' && al <= 'Z'
        add al, 32
      .endif
      .break .if al != [xbx]
      inc xsi
      inc xbx
    .endw
    .if CHRA ptr [xbx] == 0
      mov al, [xsi]
      .if al == 0 || al == ',' || al == ' ' || al == 9 || al == ';'
        mov eax, TRUE
        ret
      .endif
    .endif
    .while CHRA ptr [xsi] != 0 && CHRA ptr [xsi] != ','
      inc xsi
    .endw
  .endw
  xor eax, eax
  ret
HttpHasToken endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpHexByte
; Purpose:    Converts 2 hex digits (the part after the '%' in URLs and forms).
; Arguments:  Arg1: -> Digits, the text must be zero terminated or have 2 characters at least.
; Return:     eax = 0..255 or -1 if there are no 2 hex digits.

HttpHexByte proc pDigits:PSTRINGA
  mov xdx, pDigits
  xor eax, eax
  repeat 2
    movzx ecx, CHRA ptr [xdx]
    .if ecx >= '0' && ecx <= '9'
      sub ecx, '0'
    .elseif ecx >= 'A' && ecx <= 'F'
      sub ecx, 'A' - 10
    .elseif ecx >= 'a' && ecx <= 'f'
      sub ecx, 'a' - 10
    .else
      mov eax, -1
      ret
    .endif
    shl eax, 4
    or eax, ecx
    inc xdx
  endm
  ret
HttpHexByte endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpDecodePath
; Purpose:    Decodes the percent-encoded path of a request and refuses everything that could
;             leave the web folder or has a special meaning in Windows file names:
;               - "." and "..", and all other names that begin or end with a dot or end with a blank
;               - empty names ("//")
;               - control characters and \ : * ? " < > | and an encoded "/"
; Arguments:  Arg1: -> Destination (at least as large as the source).
;             Arg2: -> Path, it begins with "/".
; Return:     eax = 0 if succeeded, otherwise the HTTP status code of the error.

HttpDecodePath proc uses xbx xdi xsi, pDest:PSTRINGA, pPath:PSTRINGA
  mov xsi, pPath
  mov xdi, pDest
  xor ebx, ebx                                          ;Previous character
  .while TRUE
    movzx eax, CHRA ptr [xsi]
    inc xsi
    .if eax == '%'
      invoke HttpHexByte, xsi
      .if eax == -1
        mov eax, 400
        ret
      .endif
      add xsi, 2
      .if eax < ' ' || eax == '/'
        mov eax, 404
        ret
      .endif
    .endif

    .if eax == 0 || eax == '/'                          ;End of a name
      .if ebx == '.' || ebx == ' ' || (ebx == '/' && eax == '/')
        mov eax, 404
        ret
      .endif
    .elseif eax < ' ' || eax == 7Fh || eax == '\' || eax == ':' || eax == '*' || eax == '?' || \
            eax == '"' || eax == '<' || eax == '>' || eax == '|' || (eax == '.' && ebx == '/')
      mov eax, 404
      ret
    .endif
    mov [xdi], al
    inc xdi
    mov ebx, eax
    .break .if eax == 0
  .endw
  xor eax, eax
  ret
HttpDecodePath endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpMimeType
; Purpose:    Returns the content type of a file.
; Arguments:  Arg1: -> File name (ANSI).
; Return:     xax -> ANSI string.

HttpMimeType proc uses xbx xsi, pName:PSTRINGA
  xor ebx, ebx                                          ;xbx -> extension
  mov xax, pName
  .while CHRA ptr [xax] != 0
    .if CHRA ptr [xax] == '.'
      mov xbx, xax
    .elseif CHRA ptr [xax] == '/'
      xor ebx, ebx
    .endif
    inc xax
  .endw
  .if xbx != NULL
    lea xsi, szMimeTable
    .while CHRA ptr [xsi] != 0
      invoke StrICompA, xsi, xbx
      .if eax == 0
        invoke StrEndA, xsi
        inc xax
        ret
      .endif
      invoke StrEndA, xsi                               ;Skip the extension
      inc xax
      invoke StrEndA, xax                               ;Skip the type
      inc xax
      mov xsi, xax
    .endw
  .endif
  lea xax, szMimeBinary
  ret
HttpMimeType endp

; --------------------------------------------------------------------------------------------------
; Procedure:  HttpPutField
; Purpose:    Decodes a part of a form body (application/x-www-form-urlencoded) and writes it as
;             HTML text. The characters & < > " ' are escaped: the text comes from the network and
;             must never become markup of the page.
; Arguments:  Arg1: -> Destination.
;             Arg2: -> End of the destination. The output stops before it.
;             Arg3: -> Source.
;             Arg4: Number of BYTEs.
; Return:     xax -> ZTC of the output.

HttpPutField proc uses xbx xdi xsi, pDest:PSTRINGA, pDestEnd:PSTRINGA, pSource:PSTRINGA, dSize:DWORD
  mov xdi, pDest
  mov xsi, pSource
  mov ebx, dSize
  sub pDestEnd, 8                                       ;Longest output of a character + ZTC
  .while ebx != 0 && xdi < pDestEnd
    movzx eax, CHRA ptr [xsi]
    inc xsi
    dec ebx
    .if eax == '+'
      mov eax, ' '
    .elseif eax == '%' && ebx >= 2
      invoke HttpHexByte, xsi
      .if eax == -1
        mov eax, '%'                                    ;Not encoded: take it as it is
      .else
        add xsi, 2
        sub ebx, 2
      .endif
    .endif

    .if eax == '&'
      PutA $OfsCStrA("&amp;")
    .elseif eax == '<'
      PutA $OfsCStrA("&lt;")
    .elseif eax == '>'
      PutA $OfsCStrA("&gt;")
    .elseif eax == '"'
      PutA $OfsCStrA("&quot;")
    .elseif eax == 39
      PutA $OfsCStrA("&#39;")
    .else
      .if eax < ' ' && eax != 13 && eax != 10 && eax != 9
        mov eax, '?'
      .endif
      mov [xdi], al
      inc xdi
    .endif
  .endw
  mov CHRA ptr [xdi], 0
  mov xax, xdi
  ret
HttpPutField endp


; --------------------------------------------------------------------------------------------------
; Procedure:  HttpLogPush
; Purpose:    Queues a log entry for the window. Only one message is posted for all queued entries.
;             If the window can't follow, entries are dropped (the counters are always right).
; Arguments:  Arg1: -> HTTP_SHARED.
;             Arg2: -> HTTP_LOG (heap). The receiver frees it.
; Return:     Nothing.

HttpLogPush proc uses xbx xsi, pShared:PHTTP_SHARED, pEntry:POINTER
  mov xbx, pShared
  mov xsi, pEntry
  invoke EnterCriticalSection, addr [xbx].HTTP_SHARED.LogCS
  .if [xbx].HTTP_SHARED.dLogCount < HTTP_LOG_MAX
    m2m [xsi].HTTP_LOG.pNext, [xbx].HTTP_SHARED.pLogHead, xax
    mov [xbx].HTTP_SHARED.pLogHead, xsi
    xor esi, esi
    inc [xbx].HTTP_SHARED.dLogCount
    .if [xbx].HTTP_SHARED.dLogCount == 1
      invoke PostMessage, [xbx].HTTP_SHARED.hWnd, WM_APP_LOG, 0, 0
    .endif
  .endif
  invoke LeaveCriticalSection, addr [xbx].HTTP_SHARED.LogCS
  .if xsi != NULL
    MemFree xsi
  .endif
  ret
HttpLogPush endp


; ==================================================================================================
;    HttpProtocol implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.Allocate
; Purpose:    Allocates the protocol data of a connection. The buffers follow in OnAccepted, when
;             a client is really there.
; Arguments:  Arg1: -> NetComConnection.
; Return:     eax = Zero if succeeded, otherwise an error code.

Method HttpProtocol.Allocate, uses xbx xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  MemAlloc sizeof HTTP_CONN, MEM_INIT_ZERO
  .if xax == NULL
    mov eax, WSA_NOT_ENOUGH_MEMORY
    ExitMethod
  .endif
  mov [xbx].$Obj(NetComConnection).pData, xax
  m2m [xax].HTTP_CONN.dProto, [xsi].dDefaultProto, ecx

  ;OnSendQueueLow shall be called when everything was sent
  mov [xbx].$Obj(NetComConnection).dSndHighWtrMrk, 1
  mov [xbx].$Obj(NetComConnection).dSndLowWtrMrk, 0
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.Release
; Purpose:    Frees the protocol data of a connection.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.Release, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  .if xdi != NULL
    OCall xsi.LogEnd, xbx, TRUE                         ;Only if a request was not finished
    .if [xdi].HTTP_CONN.hFile != 0
      invoke CloseHandle, [xdi].HTTP_CONN.hFile
    .endif
    .if [xdi].HTTP_CONN.bCounted != FALSE
      mov xax, [xsi].pShared
      .if [xsi].dDefaultProto == HTTP_PROTO_HTTP
        lock dec [xax].HTTP_SHARED.dConnHttp
      .else
        lock dec [xax].HTTP_SHARED.dConnHttps
      .endif
    .endif
    .if [xdi].HTTP_CONN.pRcvBuf != NULL
      MemFree [xdi].HTTP_CONN.pRcvBuf
    .endif
    MemFree xdi
    mov [xbx].$Obj(NetComConnection).pData, NULL
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.OnAccepted
; Purpose:    A client has connected.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.OnAccepted, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local dOpen:DWORD

  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov xax, [xsi].pShared
  .if [xsi].dDefaultProto == HTTP_PROTO_HTTP
    mov eax, [xax].HTTP_SHARED.dConnHttp
  .else
    mov eax, [xax].HTTP_SHARED.dConnHttps
  .endif
  mov dOpen, eax
  .if $OCall(xsi.IsBlackListed?, addr [xbx].$Obj(NetComConnection).RemoteAddr) == FALSE && \
      dOpen < HTTP_MAX_CONN
    MemAlloc HTTP_RCV_SIZE + HTTP_SND_SIZE
    .if xax != NULL
      mov [xdi].HTTP_CONN.pRcvBuf, xax
      add xax, HTTP_RCV_SIZE
      mov [xdi].HTTP_CONN.pSndBuf, xax
      mov [xdi].HTTP_CONN.bCounted, TRUE
      mov xax, [xsi].pShared
      .if [xsi].dDefaultProto == HTTP_PROTO_HTTP
        lock inc [xax].HTTP_SHARED.dConnHttp
      .else
        lock inc [xax].HTTP_SHARED.dConnHttps
      .endif
      OCall xbx::NetComConnection.Admit, TRUE           ;Starts receiving
      ExitMethod
    .endif
  .endif
  OCall xbx::NetComConnection.Admit, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.IsDataComplete?
; Purpose:    Returns the number of BYTEs received. ProcessData takes all of them, so it does not
;             matter if they are a part of a request, one request or several requests.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: -> IOJob (not used).
; Return:     eax = Number of BYTEs.

Method HttpProtocol.IsDataComplete?,, pConnection:$ObjPtr(NetComConnection), pIOJob:PIOJOB
  invoke HttpGetSize, pConnection
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.ProcessData
; Purpose:    Stores the received data in the receive buffer and processes the complete requests.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: Number of BYTEs received.
; Return:     eax = Number of BYTEs that NetCom can dispose: all.

Method HttpProtocol.ProcessData, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), dSize:DWORD
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov eax, dSize
  .if [xdi].HTTP_CONN.bClosing != FALSE
    ;Rest of a refused request: ignore it, but not forever
    add [xdi].HTTP_CONN.dDiscarded, eax
    .if [xdi].HTTP_CONN.dDiscarded > HTTP_MAX_DISCARD
      OCall xsi.AbortConnection, xbx
    .endif

  .else
    add eax, [xdi].HTTP_CONN.dRcvUsed
    .if eax > HTTP_RCV_SIZE
      OCall xsi.AbortConnection, xbx
    .else
      .if [xdi].HTTP_CONN.dRcvUsed == 0
        invoke GetTickCount
        mov [xdi].HTTP_CONN.dWaitTick, eax
        mov eax, dSize
        add eax, [xdi].HTTP_CONN.dRcvUsed
      .endif
      mov ecx, eax
      mov eax, [xdi].HTTP_CONN.dRcvUsed
      mov [xdi].HTTP_CONN.dRcvUsed, ecx
      add xax, [xdi].HTTP_CONN.pRcvBuf
      invoke HttpCopyData, xbx, xax, dSize
      OCall xsi.ProcessRequests, xbx

      ;The client sends requests faster than it reads the responses: stop receiving. TCP slows
      ;it down then. OnSendQueueLow resumes. This happens only if a complete request is waiting,
      ;because HTTP_RCV_PAUSE is larger than any request. The buffer must have room for two more
      ;IOJobs: NetCom may have received them already.
      .if [xdi].HTTP_CONN.dRcvUsed > HTTP_RCV_PAUSE && [xdi].HTTP_CONN.bClosing == FALSE
        OCall xbx::NetComConnection.PauseReceive
      .endif

      ;A client that sends a request BYTE by BYTE is never idle, but occupies the connection
      .if [xdi].HTTP_CONN.dRcvUsed != 0 && [xdi].HTTP_CONN.bBusy == FALSE && \
          [xdi].HTTP_CONN.bClosing == FALSE
        invoke GetTickCount
        sub eax, [xdi].HTTP_CONN.dWaitTick
        .if eax > HTTP_MAX_WAIT
          OCall xsi.AbortConnection, xbx
        .endif
      .endif
    .endif
  .endif
  mov eax, dSize
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.ProcessRequests
; Purpose:    Processes the complete requests in the receive buffer. It stops if the rest is
;             incomplete (ProcessData continues) or if a response must be sent first
;             (OnSendQueueLow continues).
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.ProcessRequests, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local dTaken:DWORD

  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  .while [xdi].HTTP_CONN.bBusy == FALSE && [xdi].HTTP_CONN.bClosing == FALSE && \
         [xdi].HTTP_CONN.dRcvUsed != 0
    .ifBitSet [xbx].$Obj(NetComConnection).dFlags, NCC_SND_QUEUE_HIGH
      .break                                            ;OnSendQueueLow will be called
    .endif

    .if [xdi].HTTP_CONN.dHeadSize == 0
      ; --- New request ---
      mov xax, [xdi].HTTP_CONN.pRcvBuf
      .if [xdi].HTTP_CONN.dRcvUsed >= 2 && WORD ptr [xax] == 0A0Dh
        mov dTaken, 2                                   ;Empty lines before a request are allowed
        jmp @@Remove
      .endif

      mov [xdi].HTTP_CONN.bKeepAlive, FALSE             ;Values for a refused request
      mov [xdi].HTTP_CONN.dMethod, HTTP_METHOD_OTHER
      invoke HttpFindHeadEnd, [xdi].HTTP_CONN.pRcvBuf, [xdi].HTTP_CONN.dRcvUsed
      .if eax == 0
        .break .if [xdi].HTTP_CONN.dRcvUsed <= HTTP_MAX_HEAD
        mov eax, HTTP_MAX_HEAD + 1
      .endif
      mov [xdi].HTTP_CONN.dHeadSize, eax
      OCall xsi.LogBegin, xbx, [xdi].HTTP_CONN.pRcvBuf
      .if [xdi].HTTP_CONN.dHeadSize > HTTP_MAX_HEAD
        mov eax, 431
      .else
        OCall xsi.ParseHead, xbx
      .endif
      .if eax != 0
        mov [xdi].HTTP_CONN.bKeepAlive, FALSE           ;The end of the request is not known, or
        mov [xdi].HTTP_CONN.bLinger, TRUE               ;  its body is not wanted
        OCall xsi.SendError, xbx, eax, NULL
        .break
      .endif

      .if [xdi].HTTP_CONN.bExpect != FALSE
        mov eax, [xdi].HTTP_CONN.dHeadSize
        add eax, [xdi].HTTP_CONN.dBodySize
        .if eax > [xdi].HTTP_CONN.dRcvUsed
          OCall xbx::NetComConnection.QueueSend, offset szContinue, CONTINUE_SIZE
          .break
        .endif
      .endif
    .endif

    ; --- Header is complete, the body too? ---
    mov eax, [xdi].HTTP_CONN.dHeadSize
    add eax, [xdi].HTTP_CONN.dBodySize
    .break .if eax > [xdi].HTTP_CONN.dRcvUsed
    mov dTaken, eax
    invoke GetTickCount
    mov [xdi].HTTP_CONN.dStartTick, eax
    OCall xsi.CheckLogin, xbx
    .if eax != FALSE
      OCall xsi.OnRequest, xbx
    .endif
    mov [xdi].HTTP_CONN.dHeadSize, 0

  @@Remove:
    mov eax, dTaken
    sub [xdi].HTTP_CONN.dRcvUsed, eax
    .if !ZERO?
      add xax, [xdi].HTTP_CONN.pRcvBuf
      invoke MemShift, [xdi].HTTP_CONN.pRcvBuf, xax, [xdi].HTTP_CONN.dRcvUsed
    .endif
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.ParseHead
; Purpose:    Parses the request line and the header fields. The receive buffer is changed: each
;             part becomes a zero terminated string.
; Arguments:  Arg1: -> NetComConnection.
; Return:     eax = 0 if succeeded, otherwise the HTTP status code of the error.

Method HttpProtocol.ParseHead, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local pLine:PSTRINGA, pEnd:POINTER, pValue:PSTRINGA, dHosts:DWORD, bLength:DWORD, bCoded:DWORD
  local dMinor:DWORD, bNeedHost:DWORD

  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov [xdi].HTTP_CONN.dBodySize, 0
  mov [xdi].HTTP_CONN.pQuery, NULL
  mov [xdi].HTTP_CONN.pContentType, NULL
  mov [xdi].HTTP_CONN.pAuthorization, NULL
  mov [xdi].HTTP_CONN.bExpect, FALSE
  mov dHosts, 0
  mov bLength, FALSE
  mov bCoded, FALSE

  ;Split the lines. Control characters are not allowed, except the tabulator
  mov xsi, [xdi].HTTP_CONN.pRcvBuf
  mov eax, [xdi].HTTP_CONN.dHeadSize
  lea xax, [xsi + xax - 2]                              ;xax -> empty line
  mov pEnd, xax
  .while xsi < pEnd
    .if WORD ptr [xsi] == 0A0Dh
      mov WORD ptr [xsi], 0
      add xsi, 2
    .else
      .if (BYTE ptr [xsi] < ' ' && BYTE ptr [xsi] != 9) || BYTE ptr [xsi] == 7Fh
        mov eax, 400
        ExitMethod
      .endif
      inc xsi
    .endif
  .endw

  ; --- Request line: method, target, version ---
  mov xsi, [xdi].HTTP_CONN.pRcvBuf
  mov pLine, xsi
  invoke StrLScanA, xsi, ' '
  .if xax == NULL
    mov eax, 400
    ExitMethod
  .endif
  mov CHRA ptr [xax], 0
  lea xsi, [xax + 1]                                    ;xsi -> target
  invoke StrLScanA, xsi, ' '
  .if xax == NULL
    mov eax, 400
    ExitMethod
  .endif
  mov CHRA ptr [xax], 0
  lea xbx, [xax + 1]                                    ;xbx -> version
  sub xax, xsi
  .if eax > HTTP_MAX_TARGET
    mov eax, 414
    ExitMethod
  .endif

  .if DWORD ptr [xbx] != "PTTH" || CHRA ptr [xbx + 4] != '/' || CHRA ptr [xbx + 6] != '.' || \
      CHRA ptr [xbx + 5] < '0' || CHRA ptr [xbx + 5] > '9' || \
      CHRA ptr [xbx + 7] < '0' || CHRA ptr [xbx + 7] > '9' || CHRA ptr [xbx + 8] != 0
    mov eax, 400
    ExitMethod
  .endif
  .if CHRA ptr [xbx + 5] != '1'
    mov eax, 505
    ExitMethod
  .endif
  movzx eax, CHRA ptr [xbx + 7]
  sub eax, '0'
  mov dMinor, eax
  mov bNeedHost, eax                                    ;Mandatory since HTTP/1.1
  .if eax != 0
    mov [xdi].HTTP_CONN.bKeepAlive, TRUE                ;Default since HTTP/1.1
  .endif

  invoke StrCompA, pLine, $OfsCStrA("GET")
  .if eax == 0
    mov [xdi].HTTP_CONN.dMethod, HTTP_METHOD_GET
  .endif
  invoke StrCompA, pLine, $OfsCStrA("HEAD")
  .if eax == 0
    mov [xdi].HTTP_CONN.dMethod, HTTP_METHOD_HEAD
  .endif
  invoke StrCompA, pLine, $OfsCStrA("POST")
  .if eax == 0
    mov [xdi].HTTP_CONN.dMethod, HTTP_METHOD_POST
  .endif

  ;Target: "/path?query". Proxies may send "http://host/path?query"
  .if CHRA ptr [xsi] != '/'
    invoke StrCICompA, xsi, $OfsCStrA("http://"), 7
    .if eax == 0
      add xsi, 7
    .else
      invoke StrCICompA, xsi, $OfsCStrA("https://"), 8
      .if eax != 0
        mov eax, 400
        ExitMethod
      .endif
      add xsi, 8
    .endif
    invoke StrLScanA, xsi, '/'                          ;Skip the host
    .if xax == NULL
      lea xax, $CStrA("/")
    .endif
    mov xsi, xax
  .endif
  mov [xdi].HTTP_CONN.pPath, xsi
  invoke StrLScanA, xsi, '?'
  .if xax != NULL
    mov CHRA ptr [xax], 0
    inc xax
    mov [xdi].HTTP_CONN.pQuery, xax
  .endif

  ; --- Header fields: "Name: value" ---
  invoke StrEndA, xbx
  lea xsi, [xax + 2]                                    ;xsi -> next line
  .while xsi < pEnd
    mov pLine, xsi
    ;The name ends at the colon. A blank before it, or a line that begins with a blank, could be
    ;understood in different ways by different servers: refuse it
    .while CHRA ptr [xsi] > ' ' && CHRA ptr [xsi] < 7Fh && CHRA ptr [xsi] != ':'
      inc xsi
    .endw
    .if CHRA ptr [xsi] != ':' || xsi == pLine
      mov eax, 400
      ExitMethod
    .endif
    mov CHRA ptr [xsi], 0
    inc xsi
    .while CHRA ptr [xsi] == ' ' || CHRA ptr [xsi] == 9
      inc xsi
    .endw
    mov pValue, xsi
    invoke StrEndA, xsi
    lea xbx, [xax + 2]                                  ;xbx -> next line
    .while xax > xsi && (CHRA ptr [xax - 1] == ' ' || CHRA ptr [xax - 1] == 9)
      dec xax
      mov CHRA ptr [xax], 0
    .endw

    invoke StrICompA, pLine, $OfsCStrA("Host")
    .if eax == 0
      inc dHosts
    .endif

    invoke StrICompA, pLine, $OfsCStrA("Connection")
    .if eax == 0
      invoke HttpHasToken, pValue, $OfsCStrA("close")
      .if eax != FALSE
        mov [xdi].HTTP_CONN.bKeepAlive, FALSE
        mov dMinor, -1                                  ;"close" wins
      .elseif dMinor == 0
        invoke HttpHasToken, pValue, $OfsCStrA("keep-alive")
        .if eax != FALSE
          mov [xdi].HTTP_CONN.bKeepAlive, TRUE
        .endif
      .endif
    .endif

    invoke StrICompA, pLine, $OfsCStrA("Content-Type")
    .if eax == 0
      m2m [xdi].HTTP_CONN.pContentType, pValue, xax
    .endif

    invoke StrICompA, pLine, $OfsCStrA("Authorization")
    .if eax == 0
      m2m [xdi].HTTP_CONN.pAuthorization, pValue, xax
    .endif

    invoke StrICompA, pLine, $OfsCStrA("Expect")
    .if eax == 0
      invoke StrICompA, pValue, $OfsCStrA("100-continue")
      .if eax == 0
        mov [xdi].HTTP_CONN.bExpect, TRUE
      .endif
    .endif

    invoke StrICompA, pLine, $OfsCStrA("Transfer-Encoding")
    .if eax == 0
      mov bCoded, TRUE
    .endif

    invoke StrICompA, pLine, $OfsCStrA("Content-Length")
    .if eax == 0
      .if bLength != FALSE || CHRA ptr [xsi] == 0       ;More than one, or empty
        mov eax, 400
        ExitMethod
      .endif
      mov bLength, TRUE
      xor eax, eax
      .while CHRA ptr [xsi] != 0
        movzx ecx, CHRA ptr [xsi]
        sub ecx, '0'
        .if ecx > 9
          mov eax, 400
          ExitMethod
        .endif
        .if eax <= HTTP_MAX_BODY                        ;Larger values stay too large
          lea eax, [eax + 4*eax]
          lea eax, [ecx + 2*eax]
        .endif
        inc xsi
      .endw
      mov [xdi].HTTP_CONN.dBodySize, eax
    .endif
    mov xsi, xbx
  .endw

  .if dHosts > 1 || (dHosts == 0 && bNeedHost != FALSE)
    mov eax, 400
  .elseif bCoded != FALSE || [xdi].HTTP_CONN.dMethod == HTTP_METHOD_OTHER
    mov eax, 501                                        ;Chunked bodies are not supported
  .elseif [xdi].HTTP_CONN.dBodySize > HTTP_MAX_BODY
    mov eax, 413
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.CheckLogin
; Purpose:    Checks user and password, if a login is required. A refused request is answered here.
;             Without encryption everybody on the way could read the password. Other PCs must use
;             HTTPS therefore.
; Arguments:  Arg1: -> NetComConnection.
; Return:     eax = TRUE if the request can be processed, otherwise FALSE.

Method HttpProtocol.CheckLogin, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local dAddress:DWORD

  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  m2m dAddress, DWORD ptr [xbx].$Obj(NetComConnection).RemoteAddr.Address, eax
  mov xcx, [xsi].pShared
  .if [xcx].HTTP_SHARED.Login.bRequired != FALSE
    .if [xsi].dDefaultProto == HTTP_PROTO_HTTP && BYTE ptr dAddress != 127
      OCall xsi.SendError, xbx, 403, NULL
      xor eax, eax
      ExitMethod
    .endif
    invoke LoginCheck, addr [xcx].HTTP_SHARED.Login, [xdi].HTTP_CONN.pAuthorization, dAddress
    .if eax == 401
      OCall xsi.SendError, xbx, 401, \
            $OfsCStrA("WWW-Authenticate: Basic realm=", 22h, "NetCom HTTP Server", 22h, \
                      ", charset=", 22h, "UTF-8", 22h, 13, 10)
      xor eax, eax
      ExitMethod
    .elseif eax != 0
      OCall xsi.SendError, xbx, eax, $OfsCStrA("Retry-After: 60", 13, 10)
      xor eax, eax
      ExitMethod
    .endif
  .endif
  mov eax, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.OnRequest
; Purpose:    Answers a complete request. This is the place to add own addresses: compare the path
;             and answer with SendPage, SendFile or SendError. Exactly one of them must be called.
;             The body, if any, begins at pRcvBuf + dHeadSize and has dBodySize BYTEs.
; Arguments:  Arg1: -> NetComConnection. Its pData -> HTTP_CONN with the parsed request.
; Return:     Nothing.

Method HttpProtocol.OnRequest, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData

  invoke StrCompA, [xdi].HTTP_CONN.pPath, $OfsCStrA("/form")
  .if eax == 0
    .if [xdi].HTTP_CONN.dMethod == HTTP_METHOD_POST
      OCall xsi.PageForm, xbx
    .else
      OCall xsi.SendError, xbx, 405, $OfsCStrA("Allow: POST", 13, 10)
    .endif
    ExitMethod
  .endif

  .if [xdi].HTTP_CONN.dMethod == HTTP_METHOD_POST       ;All others can only be read
    OCall xsi.SendError, xbx, 405, $OfsCStrA("Allow: GET, HEAD", 13, 10)
    ExitMethod
  .endif

  invoke StrCompA, [xdi].HTTP_CONN.pPath, $OfsCStrA("/time")
  .if eax == 0
    OCall xsi.PageTime, xbx
    ExitMethod
  .endif

  invoke StrCompA, [xdi].HTTP_CONN.pPath, $OfsCStrA("/status")
  .if eax == 0
    OCall xsi.PageStatus, xbx
    ExitMethod
  .endif

  OCall xsi.SendFile, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.PageTime
; Purpose:    "/time": current local time as plain text, e.g. "2026-12-23 14:05:09".
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.PageTime, uses xbx xsi, pConnection:$ObjPtr(NetComConnection)
  local Now:SYSTEMTIME, cText[64]:CHRA, dYear:DWORD, dMonth:DWORD, dDay:DWORD
  local dHour:DWORD, dMinute:DWORD, dSecond:DWORD

  SetObject xsi
  invoke GetLocalTime, addr Now
  movzx eax, Now.wYear
  mov dYear, eax
  movzx eax, Now.wMonth
  mov dMonth, eax
  movzx eax, Now.wDay
  mov dDay, eax
  movzx eax, Now.wHour
  mov dHour, eax
  movzx eax, Now.wMinute
  mov dMinute, eax
  movzx eax, Now.wSecond
  mov dSecond, eax
  invoke wsprintfA, addr cText, $OfsCStrA("%04u-%02u-%02u %02u:%02u:%02u"), \
                    dYear, dMonth, dDay, dHour, dMinute, dSecond
  mov ebx, eax
  OCall xsi.SendPage, pConnection, 200, offset szMimeText, addr cText, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.PageStatus
; Purpose:    "/status": counters of the server as JSON.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.PageStatus, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local cText[512]:CHRA, dUptime:DWORD

  SetObject xsi
  mov xbx, [xsi].pShared
  mov xdi, [xbx].HTTP_SHARED.pEngine
  invoke HttpUptime, xbx
  mov dUptime, eax
  invoke wsprintfA, addr cText, offset szStatusFormat, dUptime, \
                    [xbx].HTTP_SHARED.dConnHttp, [xbx].HTTP_SHARED.dConnHttps, \
                    [xbx].HTTP_SHARED.dRequests, [xbx].HTTP_SHARED.dRequestsOK, \
                    [xbx].HTTP_SHARED.dRequestsFailed, \
                    [xdi].$Obj(NetComEngine).dBytesIn, [xdi].$Obj(NetComEngine).dBytesOut, \
                    [xdi].$Obj(NetComEngine).dWorkerCount
  mov ebx, eax
  OCall xsi.SendPage, pConnection, 200, offset szMimeJson, addr cText, ebx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.PageForm
; Purpose:    "/form": shows the fields of a submitted form.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.PageForm, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local pPage:PSTRINGA, pLimit:PSTRINGA, pBodyEnd:PSTRINGA, dNameSize:DWORD, dSize:DWORD
  local pConn:POINTER, pObj:POINTER

  SetObject xsi
  mov pObj, xsi
  mov xbx, pConnection
  mov xbx, [xbx].$Obj(NetComConnection).pData           ;xbx -> HTTP_CONN

  ;Only the default encoding of HTML forms
  xor eax, eax
  .if [xbx].HTTP_CONN.pContentType != NULL
    invoke HttpHasToken, [xbx].HTTP_CONN.pContentType, $OfsCStrA("application/x-www-form-urlencoded")
  .endif
  .if eax == FALSE
    OCall xsi.SendError, pConnection, 415, NULL
    ExitMethod
  .endif

  ;The page is built in the send buffer, behind the space for the header
  mov xdi, [xbx].HTTP_CONN.pSndBuf
  add xdi, HTTP_HEAD_RESERVE
  mov pPage, xdi
  lea xax, [xdi + HTTP_MAX_PAGE - 512]                  ;Leave room for the end of the page
  mov pLimit, xax
  PutA offset szPageStart
  PutA $OfsCStrA("Form received")
  PutA offset szPageBody
  PutA $OfsCStrA("Form received")
  PutA offset szFormStart

  mov xsi, [xbx].HTTP_CONN.pRcvBuf
  mov eax, [xbx].HTTP_CONN.dHeadSize
  add xsi, xax                                          ;xsi -> name=value&name=value...
  mov eax, [xbx].HTTP_CONN.dBodySize
  add xax, xsi
  mov pBodyEnd, xax
  .while xsi < pBodyEnd && xdi < pLimit
    mov xbx, xsi                                        ;xbx -> end of the name
    .while xbx < pBodyEnd && CHRA ptr [xbx] != '=' && CHRA ptr [xbx] != '&'
      inc xbx
    .endw
    .if xbx != xsi
      PutA offset szFormRow
      mov xax, xbx
      sub xax, xsi
      mov dNameSize, eax
      invoke HttpPutField, xdi, pLimit, xsi, dNameSize
      mov xdi, xax
      PutA offset szFormCell
      mov xsi, xbx
      .if xbx < pBodyEnd && CHRA ptr [xbx] == '='
        inc xsi                                         ;xsi -> value
        inc xbx
        .while xbx < pBodyEnd && CHRA ptr [xbx] != '&'
          inc xbx
        .endw
      .endif
      mov xax, xbx
      sub xax, xsi
      mov dNameSize, eax
      invoke HttpPutField, xdi, pLimit, xsi, dNameSize
      mov xdi, xax
      PutA offset szFormRowEnd
    .elseif xbx < pBodyEnd && CHRA ptr [xbx] == '='     ;Field without a name: skip it
      .while xbx < pBodyEnd && CHRA ptr [xbx] != '&'
        inc xbx
      .endw
    .endif
    lea xsi, [xbx + 1]                                  ;Skip the '&'
  .endw

  mov xax, pLimit
  sub xax, 8                                            ;See HttpPutField
  .if xdi >= xax
    PutA offset szFormCut
  .else
    PutA offset szFormEnd
  .endif
  PutA offset szPageEnd
  sub xdi, pPage
  mov xsi, pObj
  OCall xsi.SendPage, pConnection, 200, offset szMimeHtml, pPage, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.BuildHead
; Purpose:    Writes a response header into the send buffer.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: HTTP status code.
;             Arg3: -> Content type.
;             Arg4: -> QWORD: size of the content.
;             Arg5: -> Additional header lines, each with CR LF, or NULL.
; Return:     eax = Size of the header, HTTP_HEAD_RESERVE at most.

Method HttpProtocol.BuildHead, uses xbx xdi, pConnection:$ObjPtr(NetComConnection), dStatus:DWORD, \
                               pType:PSTRINGA, pSize:POINTER, pExtra:PSTRINGA
  local Now:SYSTEMTIME, pDay:PSTRINGA, pMonth:PSTRINGA, dDay:DWORD, dYear:DWORD
  local dHour:DWORD, dMinute:DWORD, dSecond:DWORD, pReason:PSTRINGA

  mov xbx, pConnection
  mov xbx, [xbx].$Obj(NetComConnection).pData
  mov xdi, [xbx].HTTP_CONN.pSndBuf
  invoke HttpReason, dStatus
  mov pReason, xax

  invoke GetSystemTime, addr Now
  movzx eax, Now.wDayOfWeek
  shl eax, 2                                            ;4 characters each
  lea xcx, szDays
  add xax, xcx
  mov pDay, xax
  movzx eax, Now.wMonth
  dec eax
  shl eax, 2
  lea xcx, szMonths
  add xax, xcx
  mov pMonth, xax
  movzx eax, Now.wDay
  mov dDay, eax
  movzx eax, Now.wYear
  mov dYear, eax
  movzx eax, Now.wHour
  mov dHour, eax
  movzx eax, Now.wMinute
  mov dMinute, eax
  movzx eax, Now.wSecond
  mov dSecond, eax
  invoke wsprintfA, xdi, offset szHeadFormat, dStatus, pReason, \
                    pDay, dDay, pMonth, dYear, dHour, dMinute, dSecond, pType
  add xdi, xax
  mov xax, pSize
  invoke uqword2decA, xdi, QWORD ptr [xax]
  invoke StrEndA, xdi
  mov xdi, xax
  .if [xbx].HTTP_CONN.bKeepAlive != FALSE
    PutA offset szHeadKeep
  .else
    PutA offset szHeadClose
  .endif
  .if pExtra != NULL
    PutA pExtra
  .endif
  mov DWORD ptr [xdi], 0A0Dh                            ;Empty line + ZTC
  add xdi, 2
  sub xdi, [xbx].HTTP_CONN.pSndBuf
  mov eax, edi
  mov xcx, [xbx].HTTP_CONN.pLog
  .if xcx != NULL
    m2m [xcx].HTTP_LOG.dStatus, dStatus, edx
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.SendPage
; Purpose:    Queues a complete response.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: HTTP status code.
;             Arg3: -> Content type.
;             Arg4: -> Content. It may be in the send buffer from HTTP_HEAD_RESERVE on.
;             Arg5: Size of the content, HTTP_MAX_PAGE at most.
; Return:     Nothing.

Method HttpProtocol.SendPage, uses xsi, pConnection:$ObjPtr(NetComConnection), dStatus:DWORD, \
                              pType:PSTRINGA, pContent:PSTRINGA, dSize:DWORD
  SetObject xsi
  OCall xsi.SendResponse, pConnection, dStatus, pType, pContent, dSize, NULL
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.SendResponse
; Purpose:    Like SendPage, with additional header lines.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: HTTP status code.
;             Arg3: -> Content type.
;             Arg4: -> Content. It may be in the send buffer from HTTP_HEAD_RESERVE on.
;             Arg5: Size of the content, HTTP_MAX_PAGE at most.
;             Arg6: -> Additional header lines, each with CR LF, or NULL.
; Return:     Nothing.

Method HttpProtocol.SendResponse, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), \
                                  dStatus:DWORD, pType:PSTRINGA, pContent:PSTRINGA, dSize:DWORD, \
                                  pExtra:PSTRINGA
  local qSize:QWORD, dTotal:DWORD

  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  m2m DWORD ptr qSize[0], dSize, eax
  mov DWORD ptr qSize[4], 0
  OCall xsi.BuildHead, xbx, dStatus, pType, addr qSize, pExtra
  mov dTotal, eax
  .if [xdi].HTTP_CONN.dMethod != HTTP_METHOD_HEAD && dSize != 0
    add xax, [xdi].HTTP_CONN.pSndBuf                    ;Header and content leave together
    invoke MemShift, xax, pContent, dSize
    mov eax, dSize
    add dTotal, eax
  .endif
  OCall xsi.QueueBlock, xbx, dTotal
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.QueueBlock
; Purpose:    Queues the content of the send buffer. NetCom copies the data.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: Number of BYTEs.
; Return:     eax = TRUE if succeeded, FALSE if the connection is broken.

Method HttpProtocol.QueueBlock, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), dSize:DWORD
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov [xdi].HTTP_CONN.bBusy, TRUE                       ;OnSendQueueLow finishes the response
  OCall xbx::NetComConnection.QueueSend, [xdi].HTTP_CONN.pSndBuf, dSize
  .if eax == dSize
    mov xcx, [xdi].HTTP_CONN.pLog
    .if xcx != NULL
      add DWORD ptr [xcx].HTTP_LOG.qSize[0], eax
      adc DWORD ptr [xcx].HTTP_LOG.qSize[4], 0
    .endif
    mov eax, TRUE
  .else
    OCall xsi.AbortConnection, xbx
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.SendError
; Purpose:    Queues a small page with an error or a status text.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: HTTP status code.
;             Arg3: -> Additional header lines, each with CR LF, or NULL.
; Return:     Nothing.

Method HttpProtocol.SendError, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), \
                               dStatus:DWORD, pExtra:PSTRINGA
  local cText[64]:CHRA, pReason:PSTRINGA

  SetObject xsi
  mov xbx, pConnection
  mov xbx, [xbx].$Obj(NetComConnection).pData
  invoke HttpReason, dStatus
  mov pReason, xax
  invoke wsprintfA, addr cText, $OfsCStrA("%u %s"), dStatus, pReason

  mov xbx, [xbx].HTTP_CONN.pSndBuf
  add xbx, HTTP_HEAD_RESERVE                            ;xbx -> page
  mov xdi, xbx
  PutA offset szPageStart
  PutA addr cText
  PutA offset szPageBody
  PutA addr cText
  PutA offset szHeadEnd
  PutA offset szPageEnd
  sub xdi, xbx
  OCall xsi.SendResponse, pConnection, dStatus, offset szMimeHtml, xbx, edi, pExtra
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.SendFile
; Purpose:    Answers with the file of the web folder that belongs to the path of the request.
;             A folder is answered with its index.html, there are no directory listings.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.
; Notes:      Two checks keep the client inside the web folder: HttpDecodePath refuses all paths
;             with "..", drives etc. And the final path of the opened file must begin with the web
;             folder, so a link (junction) inside of it can't lead outside either.

Method HttpProtocol.SendFile, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  local pPaths:POINTER, dStatus:DWORD, dMaxChars:DWORD, pName:POINTER, dRoot:DWORD
  local pShr:POINTER, dHead:DWORD, hFile:HANDLE

  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  m2m pShr, [xsi].pShared, xax
  mov xcx, pShr
  m2m dRoot, [xcx].HTTP_SHARED.dRootLen, eax

  MemAlloc sizeof HTTP_PATHS
  .if xax == NULL
    OCall xsi.SendError, xbx, 500, NULL
    ExitMethod
  .endif
  mov pPaths, xax
  mov xbx, xax                                          ;xbx -> HTTP_PATHS

  ; --- Path of the request -> file name ---
  invoke HttpDecodePath, addr [xbx].HTTP_PATHS.cPath, [xdi].HTTP_CONN.pPath
  mov dStatus, eax
  .if eax == 0
    invoke StrEndA, addr [xbx].HTTP_PATHS.cPath
    .if CHRA ptr [xax - 1] == '/'
      invoke StrCopyA, xax, $OfsCStrA("index.html")
    .endif

    mov xax, pShr
    invoke StrCopyW, addr [xbx].HTTP_PATHS.wFile, addr [xax].HTTP_SHARED.wRoot
    mov eax, dRoot
    lea xax, [xbx + 2*xax].HTTP_PATHS.wFile
    mov pName, xax
    mov eax, HTTP_MAX_PATH
    sub eax, dRoot
    mov dMaxChars, eax
    invoke MultiByteToWideChar, CP_UTF8, MB_ERR_INVALID_CHARS, addr [xbx].HTTP_PATHS.cPath, -1, \
                                pName, dMaxChars
    .if eax == 0
      mov dStatus, 400                                  ;No valid UTF-8
    .else
      mov xax, pName
      .while CHRW ptr [xax] != 0
        .if CHRW ptr [xax] == '/'
          mov CHRW ptr [xax], '\'
        .endif
        add xax, sizeof(CHRW)
      .endw
      invoke GetFileAttributesW, addr [xbx].HTTP_PATHS.wFile
      .if eax == INVALID_FILE_ATTRIBUTES
        mov dStatus, 404
      .else
        mov ecx, eax
        and ecx, FILE_ATTRIBUTE_HIDDEN or FILE_ATTRIBUTE_SYSTEM
        .if ecx != 0
          mov dStatus, 404
        .else
          and eax, FILE_ATTRIBUTE_DIRECTORY
          .if eax != 0
            mov dStatus, 301                            ;"/folder" -> "/folder/"
          .endif
        .endif
      .endif
    .endif
  .endif

  ; --- Open the file and check where it really is ---
  .if dStatus == 0
    invoke CreateFileW, addr [xbx].HTTP_PATHS.wFile, GENERIC_READ, \
                        FILE_SHARE_READ or FILE_SHARE_WRITE or FILE_SHARE_DELETE, NULL, \
                        OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0
    .if xax == INVALID_HANDLE_VALUE
      mov dStatus, 403
      invoke GetLastError
      .if eax == ERROR_FILE_NOT_FOUND || eax == ERROR_PATH_NOT_FOUND
        mov dStatus, 404
      .endif
    .else
      mov hFile, xax
      mov dStatus, 404
      invoke GetFileType, hFile
      .if eax == FILE_TYPE_DISK
        invoke GetFinalPathNameByHandleW, hFile, addr [xbx].HTTP_PATHS.wFinal, HTTP_MAX_PATH, 0
        .if eax != 0 && eax < HTTP_MAX_PATH
          mov xax, pShr
          invoke StrCCompW, addr [xbx].HTTP_PATHS.wFinal, addr [xax].HTTP_SHARED.wRoot, dRoot
          mov ecx, dRoot
          .if eax == 0 && [xbx + 2*xcx].HTTP_PATHS.wFinal == '\'
            invoke GetFileSizeEx, hFile, addr [xdi].HTTP_CONN.qFileLeft
            .if eax != FALSE
              mov dStatus, 200
            .endif
          .endif
        .endif
      .endif
      .if dStatus != 200
        invoke CloseHandle, hFile
      .endif
    .endif
  .endif

  .if dStatus == 200
    ; --- Send the header and the first part of the file, OnSendQueueLow sends the rest ---
    m2m [xdi].HTTP_CONN.hFile, hFile, xax
    invoke HttpMimeType, addr [xbx].HTTP_PATHS.cPath
    mov pName, xax
    OCall xsi.BuildHead, pConnection, 200, pName, addr [xdi].HTTP_CONN.qFileLeft, NULL
    mov dHead, eax
    .if [xdi].HTTP_CONN.dMethod == HTTP_METHOD_HEAD
      mov DWORD ptr [xdi].HTTP_CONN.qFileLeft[0], 0
      mov DWORD ptr [xdi].HTTP_CONN.qFileLeft[4], 0
    .endif
    OCall xsi.SendBlock, pConnection, dHead

  .elseif dStatus == 301
    ;Redirect to the same address with a slash at the end
    lea xdi, [xbx].HTTP_PATHS.wFinal                    ;Used as ANSI buffer: large enough
    mov xbx, pConnection
    mov xbx, [xbx].$Obj(NetComConnection).pData
    PutA $OfsCStrA("Location: ")
    PutA [xbx].HTTP_CONN.pPath
    PutA $OfsCStrA("/")
    .if [xbx].HTTP_CONN.pQuery != NULL
      PutA $OfsCStrA("?")
      PutA [xbx].HTTP_CONN.pQuery
    .endif
    PutA $OfsCStrA(13, 10)
    mov xax, pPaths
    OCall xsi.SendError, pConnection, 301, addr [xax].HTTP_PATHS.wFinal

  .else
    OCall xsi.SendError, pConnection, dStatus, NULL
  .endif
  MemFree pPaths
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.SendBlock
; Purpose:    Fills the send buffer with the next part of the file and queues it. After the last
;             part, the file is closed.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: Number of BYTEs already in the send buffer (header).
; Return:     eax = TRUE if succeeded, FALSE if the connection was aborted.

Method HttpProtocol.SendBlock, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), dUsed:DWORD
  local dSize:DWORD, dRead:DWORD, pDest:POINTER

  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov eax, HTTP_SND_SIZE
  sub eax, dUsed
  .if DWORD ptr [xdi].HTTP_CONN.qFileLeft[4] == 0 && DWORD ptr [xdi].HTTP_CONN.qFileLeft[0] < eax
    mov eax, DWORD ptr [xdi].HTTP_CONN.qFileLeft[0]
  .endif
  mov dSize, eax

  .if eax != 0
    mov dRead, 0
    mov eax, dUsed
    add xax, [xdi].HTTP_CONN.pSndBuf
    mov pDest, xax
    invoke ReadFile, [xdi].HTTP_CONN.hFile, pDest, dSize, addr dRead, NULL
    mov ecx, dRead
    .if eax == FALSE || ecx != dSize
      ;The announced size can't be sent anymore. Closing the connection tells it to the client
      OCall xsi.AbortConnection, xbx
      xor eax, eax
      ExitMethod
    .endif
    sub DWORD ptr [xdi].HTTP_CONN.qFileLeft[0], ecx
    sbb DWORD ptr [xdi].HTTP_CONN.qFileLeft[4], 0
  .endif

  mov eax, DWORD ptr [xdi].HTTP_CONN.qFileLeft[0]
  or eax, DWORD ptr [xdi].HTTP_CONN.qFileLeft[4]
  .if eax == 0
    invoke CloseHandle, [xdi].HTTP_CONN.hFile
    mov [xdi].HTTP_CONN.hFile, 0
  .endif
  mov eax, dUsed
  add eax, dSize
  OCall xsi.QueueBlock, xbx, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.OnSendQueueLow
; Purpose:    Everything that was queued is sent now. Continue with the file, or finish the
;             response and process the next request.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.OnSendQueueLow, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  .if xdi != NULL && [xdi].HTTP_CONN.bClosing == FALSE

    .if [xdi].HTTP_CONN.hFile != 0
      ;Some blocks at once, so the network does not have to wait for the disk
      mov ebx, HTTP_SND_BLOCKS
      .while ebx != 0 && [xdi].HTTP_CONN.hFile != 0
        OCall xsi.SendBlock, pConnection, 0
        .break .if eax == FALSE
        dec ebx
      .endw
      ExitMethod
    .endif

    .if [xdi].HTTP_CONN.bBusy != FALSE
      ; --- Response complete ---
      mov [xdi].HTTP_CONN.bBusy, FALSE
      invoke GetTickCount
      mov [xdi].HTTP_CONN.dWaitTick, eax
      OCall xsi.LogEnd, xbx, FALSE
      .if [xdi].HTTP_CONN.bKeepAlive == FALSE
        OCall xsi.CloseConnection, xbx
        ExitMethod
      .endif
    .endif

    OCall xsi.ProcessRequests, xbx                      ;Requests that arrived in the meantime
    .if [xdi].HTTP_CONN.bClosing == FALSE
      .if [xdi].HTTP_CONN.dRcvUsed <= HTTP_RCV_PAUSE
        OCall xbx::NetComConnection.ResumeReceive
      .endif
      .if [xdi].HTTP_CONN.bPeerClosed != FALSE && [xdi].HTTP_CONN.bBusy == FALSE
        OCall xsi.CloseConnection, xbx
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.CloseConnection
; Purpose:    Closes the connection after the last response.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.
; Notes:      If data of the client is still unread, closing the socket at once would reset the
;             connection, and the client could lose the response. So only the end of our data is
;             signaled (FIN), and the client closes the connection. The inactivity timeout of the
;             supervisor limits the waiting time.
;             With TLS, "close_notify" is sent and answered. OnDisconnected closes the socket.

Method HttpProtocol.CloseConnection, uses xbx xdi, pConnection:$ObjPtr(NetComConnection)
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov [xdi].HTTP_CONN.bClosing, TRUE
  .ifBitClr [xbx].$Obj(NetComConnection).dFlags, NCC_DISCONNECT_POSTED
    .if [xdi].HTTP_CONN.bLinger != FALSE || [xbx].$Obj(NetComConnection).pTLSContext != NULL
      OCall xbx::NetComConnection.Disconnect, SD_SEND
      ExitMethod
    .endif
  .endif
  OCall xbx::NetComConnection.QueueDestroy
  OCall xbx::NetComConnection.Close, FALSE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.AbortConnection
; Purpose:    Resets the connection after an error.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpProtocol.AbortConnection, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov [xdi].HTTP_CONN.bClosing, TRUE
  OCall xsi.LogEnd, xbx, TRUE
  OCall xbx::NetComConnection.QueueDestroy
  OCall xbx::NetComConnection.Close, TRUE
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.OnDisconnected
; Purpose:    One side has ended the connection.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: Direction (not used).
;             Arg3: Result (not used).
; Return:     Nothing.

Method HttpProtocol.OnDisconnected, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), \
                                    dDirection:DWORD, dResult:DWORD
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  .if xdi == NULL
    ExitMethod
  .endif

  .if [xdi].HTTP_CONN.bClosing != FALSE
    ;Answer to CloseConnection. Without TLS, the client may still be sending: see there
    OCall xbx::NetComConnection.QueueDestroy
    .if [xbx].$Obj(NetComConnection).pTLSContext != NULL
      OCall xbx::NetComConnection.Close, FALSE
    .endif

  .else
    ;The client was first. It may have closed only its half of the connection and still wait for
    ;the response: OnSendQueueLow closes the connection then.
    mov [xdi].HTTP_CONN.bPeerClosed, TRUE
    .if [xbx].$Obj(NetComConnection).pTLSContext == NULL
      mov eax, [xbx].$Obj(NetComConnection).dFlags
      and eax, NCC_CLOSED or NCC_SND_QUEUE_HIGH
      .if eax == NCC_SND_QUEUE_HIGH                     ;Not closed and still sending
        ExitMethod
      .endif
    .endif
    mov [xdi].HTTP_CONN.bClosing, TRUE
    OCall xsi.LogEnd, xbx, TRUE
    OCall xbx::NetComConnection.QueueDestroy
    OCall xbx::NetComConnection.Close, FALSE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.LogBegin
; Purpose:    Creates the log entry of a request.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: -> Text. It ends at CR, LF, ZTC or " HTTP/".
; Return:     Nothing.

Method HttpProtocol.LogBegin, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), pText:PSTRINGA
  local cText[HTTP_LOG_REQ_LEN]:CHRA, dIP0:DWORD, dIP1:DWORD, dIP2:DWORD, dIP3:DWORD, dPort:DWORD

  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  invoke GetTickCount
  mov [xdi].HTTP_CONN.dStartTick, eax
  MemAlloc sizeof HTTP_LOG, MEM_INIT_ZERO
  .if xax != NULL
    mov [xdi].HTTP_CONN.pLog, xax
    m2m [xax].HTTP_LOG.dProto, [xdi].HTTP_CONN.dProto, ecx
    mov xdi, xax                                        ;xdi -> HTTP_LOG
    invoke GetLocalTime, addr [xdi].HTTP_LOG.Time

    mov xsi, pText
    xor ecx, ecx
    .while ecx < HTTP_LOG_REQ_LEN - 1
      mov al, [xsi + xcx]
      .break .if al == 0 || al == 13 || al == 10
      .break .if al == ' ' && DWORD ptr [xsi + xcx + 1] == "PTTH"
      mov cText[xcx], al
      inc ecx
    .endw
    mov cText[xcx], 0
    invoke HttpAnsiToText, addr [xdi].HTTP_LOG.cRequest, addr cText, HTTP_LOG_REQ_LEN

    lea xsi, [xbx].$Obj(NetComConnection).RemoteAddr
    movzx eax, [xsi].NETCOMADDR.wPort
    xchg al, ah                                         ;Network byte order
    mov dPort, eax
    movzx eax, BYTE ptr [xsi].NETCOMADDR.Address[0]
    mov dIP0, eax
    movzx eax, BYTE ptr [xsi].NETCOMADDR.Address[1]
    mov dIP1, eax
    movzx eax, BYTE ptr [xsi].NETCOMADDR.Address[2]
    mov dIP2, eax
    movzx eax, BYTE ptr [xsi].NETCOMADDR.Address[3]
    mov dIP3, eax
    invoke wsprintf, addr [xdi].HTTP_LOG.cClient, $OfsCStr("%u.%u.%u.%u:%u"), \
                     dIP0, dIP1, dIP2, dIP3, dPort
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpProtocol.LogEnd
; Purpose:    Completes the log entry of the current request, updates the counters and hands the
;             entry over to the window. PostMessage is used, because SendMessage would make this
;             thread wait for the window.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: TRUE = the response was not sent completely.
; Return:     Nothing.

Method HttpProtocol.LogEnd, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), bAborted:DWORD
  SetObject xsi
  mov xdi, pConnection
  mov xdi, [xdi].$Obj(NetComConnection).pData
  mov xbx, [xdi].HTTP_CONN.pLog                         ;xbx -> HTTP_LOG
  .if xbx != NULL
    mov [xdi].HTTP_CONN.pLog, NULL
    m2m [xbx].HTTP_LOG.bAborted, bAborted, eax
    invoke GetTickCount
    sub eax, [xdi].HTTP_CONN.dStartTick
    mov [xbx].HTTP_LOG.dDuration, eax

    .if [xbx].HTTP_LOG.dProto != HTTP_PROTO_TLS         ;A failed handshake is not a request
      mov xcx, [xsi].pShared
      lock inc [xcx].HTTP_SHARED.dRequests
      mov eax, [xbx].HTTP_LOG.dStatus
      .if eax >= 200 && eax < 400 && bAborted == FALSE
        lock inc [xcx].HTTP_SHARED.dRequestsOK
      .else
        lock inc [xcx].HTTP_SHARED.dRequestsFailed
      .endif
    .endif
    invoke HttpLogPush, [xsi].pShared, xbx
  .endif
MethodEnd


; ==================================================================================================
;    HttpCertProvider implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     HttpCertProvider.IsCertUsable
; Purpose:    Checks if a certificate is valid, has the right usage and belongs to pHostName.
;             "*.example.com" stands for one more name, e.g. "www.example.com".
; Arguments:  Arg1: -> CERT_CONTEXT.
; Return:     eax = TRUE if usable, otherwise FALSE.

Method HttpCertProvider.IsCertUsable, uses xbx xdi xsi, pCertContext:POINTER
  local cNames[512]:CHR                                 ;ZTCs one after the other, "" = end

  SetObject xsi
  ACall xsi.IsCertUsable, pCertContext
  .if eax != FALSE && [xsi].pHostName != NULL
    invoke MemZero, addr cNames, sizeof cNames
    invoke CertGetNameString, pCertContext, CERT_NAME_DNS_TYPE, CERT_NAME_SEARCH_ALL_NAMES_FLAG, NULL, \
                              addr cNames, lengthof cNames - 1
    xor edi, edi
    lea xbx, cNames
    .while CHR ptr [xbx] != 0
      mov xax, [xsi].pHostName
      .if CHR ptr [xbx] == '*'
        invoke StrLScan, xax, '.'
        add xbx, sizeof(CHR)
      .endif
      .if xax != NULL
        invoke StrIComp, xbx, xax
        .if eax == 0
          mov edi, TRUE
          .break
        .endif
      .endif
      invoke StrEnd, xbx
      lea xbx, [xax + sizeof(CHR)]
    .endw
    mov eax, edi
  .endif
MethodEnd


; ==================================================================================================
;    HttpsProtocol implementation
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.Init
; Purpose:    Initializes the protocol and creates the TLS configuration: TLS 1.2 and TLS 1.3, no
;             client certificates.
; Arguments:  Arg1: -> Owner object.
; Return:     eax = Zero if succeeded, otherwise an error code.

Method HttpsProtocol.Init, uses xsi, pOwner:POINTER
  local pName:POINTER

  SetObject xsi
  ACall xsi.Init, pOwner

  New HttpCertProvider
  .if xax == NULL
    mov eax, WSA_NOT_ENOUGH_MEMORY
    ExitMethod
  .endif
  mov [xsi].pCertProvider, xax
  OCall [xsi].pCertProvider::HttpCertProvider.Init, xsi
  OCall [xsi].pCertProvider::HttpCertProvider.SetStoreScope, CERT_SYSTEM_STORE_CURRENT_USER
  OCall [xsi].pCertProvider::HttpCertProvider.SetStoreName, offset szHttpCertStore
  mov xax, [xsi].pShared
  mov xax, [xax].HTTP_SHARED.pCertName
  mov xcx, [xsi].pCertProvider
  mov [xcx].$Obj(HttpCertProvider).pHostName, xax
  .if xax == NULL
    lea xax, szHttpCertSubject
  .else
    lea xax, szHttpCertAll                              ;IsCertUsable compares the names
  .endif
  mov pName, xax
  OCall [xsi].pCertProvider::HttpCertProvider.SetSearchCriteria, TLS_SEARCH_BY_SUBJECT, pName

  New TLS_Connection_Config
  .if xax == NULL
    mov eax, WSA_NOT_ENOUGH_MEMORY
    ExitMethod
  .endif
  mov [xsi].pTLSConfig, xax
  OCall [xsi].pTLSConfig::TLS_Connection_Config.Init, xsi
  OCall [xsi].pTLSConfig::TLS_Connection_Config.SetAllowedProtocols, SP_PROT_TLS1_2 or SP_PROT_TLS1_3
  OCall [xsi].pTLSConfig::TLS_Connection_Config.SetServerCertProvider, [xsi].pCertProvider
  xor eax, eax
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.Done
; Purpose:    Finalizes the protocol. Call it after NetComEngine.Done: the connections use the TLS
;             configuration.
; Arguments:  None.
; Return:     Nothing.

Method HttpsProtocol.Done, uses xsi
  SetObject xsi
  .if [xsi].pTLSConfig != NULL
    Destroy [xsi].pTLSConfig
    mov [xsi].pTLSConfig, NULL
  .endif
  .if [xsi].pCertProvider != NULL
    Destroy [xsi].pCertProvider
    mov [xsi].pCertProvider, NULL
  .endif
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.HasCertificate
; Purpose:    Checks if there is a certificate the server can use (validity, usage, private key).
; Arguments:  None.
; Return:     eax = TRUE or FALSE.

Method HttpsProtocol.HasCertificate, uses xsi
  SetObject xsi
  OCall [xsi].pCertProvider::HttpCertProvider.ClearCertCache
  OCall [xsi].pCertProvider::HttpCertProvider.FindCert
  .if xax != NULL
    invoke CertFreeCertificateContext, xax
    mov eax, TRUE
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.GetCertEnd
; Purpose:    Returns the last day of the certificate.
; Arguments:  Arg1: -> SYSTEMTIME (local time).
; Return:     eax = TRUE if succeeded, FALSE if there is no certificate.

Method HttpsProtocol.GetCertEnd, uses xbx xdi xsi, pTime:POINTER
  local LocalTime:FILETIME

  SetObject xsi
  xor edi, edi
  OCall [xsi].pCertProvider::HttpCertProvider.FindCert
  .if xax != NULL
    mov xbx, xax                                        ;xbx -> CERT_CONTEXT
    mov xax, [xbx].CERT_CONTEXT.pCertInfo
    lea xcx, [xax].CERT_INFO.NotAfter
    invoke FileTimeToLocalFileTime, xcx, addr LocalTime
    invoke FileTimeToSystemTime, addr LocalTime, pTime
    mov edi, eax
    invoke CertFreeCertificateContext, xbx
  .endif
  mov eax, edi
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.TrustCertificate
; Purpose:    Adds the certificate of the server to the trusted root certificates of the current
;             user, so browsers accept it. Windows asks the user for permission. Only the
;             certificate is copied, not the private key.
; Arguments:  None.
; Return:     eax = TRUE if the certificate is trusted now, otherwise FALSE.

Method HttpsProtocol.TrustCertificate, uses xbx xdi xsi
  local dResult:DWORD

  SetObject xsi
  mov dResult, FALSE
  OCall [xsi].pCertProvider::HttpCertProvider.ClearCertCache
  OCall [xsi].pCertProvider::HttpCertProvider.FindCert
  .if xax != NULL
    mov xbx, xax                                        ;xbx -> CERT_CONTEXT
    invoke CertOpenStore, CERT_STORE_PROV_SYSTEM, 0, 0, CERT_SYSTEM_STORE_CURRENT_USER, \
                          $OfsCStr("Root")
    .if xax != NULL
      mov xdi, xax                                      ;xdi = Store handle
      invoke CertAddEncodedCertificateToStore, xdi, X509_ASN_ENCODING, \
                                               [xbx].CERT_CONTEXT.pbCertEncoded, \
                                               [xbx].CERT_CONTEXT.cbCertEncoded, \
                                               CERT_STORE_ADD_USE_EXISTING, NULL
      mov dResult, eax
      invoke CertCloseStore, xdi, 0
    .endif
    invoke CertFreeCertificateContext, xbx
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.Allocate
; Purpose:    Adds a TLS context to the connection. Without it the connection would not be
;             encrypted, so a failure must be reported.
; Arguments:  Arg1: -> NetComConnection.
; Return:     eax = Zero if succeeded, otherwise an error code.

Method HttpsProtocol.Allocate, uses xbx xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  ACall xsi.Allocate, xbx
  .if eax == 0
    New TLS_SChannelContext
    .if xax == NULL
      MemFree [xbx].$Obj(NetComConnection).pData
      mov [xbx].$Obj(NetComConnection).pData, NULL
      mov eax, WSA_NOT_ENOUGH_MEMORY
    .else
      mov [xbx].$Obj(NetComConnection).pTLSContext, xax
      OCall xax::TLS_SChannelContext.Init, xbx
      xor eax, eax
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.Release
; Purpose:    Frees the TLS context and the protocol data of a connection.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpsProtocol.Release, uses xbx xsi, pConnection:$ObjPtr(NetComConnection)
  SetObject xsi
  mov xbx, pConnection
  mov xax, [xbx].$Obj(NetComConnection).pTLSContext
  .if xax != NULL
    Destroy xax
    mov [xbx].$Obj(NetComConnection).pTLSContext, NULL
  .endif
  ACall xsi.Release, xbx
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.OnConfigureTLS
; Purpose:    Returns the TLS configuration for a new connection.
; Arguments:  Arg1: -> NetComConnection.
; Return:     xax -> TLS_Connection_Config.

Method HttpsProtocol.OnConfigureTLS,, pConnection:$ObjPtr(NetComConnection)
  SetObject xcx
  mov xax, [xcx].pTLSConfig
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.OnHandshakeComplete
; Purpose:    The connection is encrypted now. Stores the TLS version for the activity log.
; Arguments:  Arg1: -> NetComConnection.
; Return:     Nothing.

Method HttpsProtocol.OnHandshakeComplete, uses xbx, pConnection:$ObjPtr(NetComConnection)
  mov xbx, pConnection
  OCall [xbx].$Obj(NetComConnection).pTLSContext::TLS_Context.GetNegotiatedProtocol
  mov xcx, [xbx].$Obj(NetComConnection).pData
  .if eax == SP_PROT_TLS1_3_SERVER
    mov [xcx].HTTP_CONN.dProto, HTTP_PROTO_TLS13
  .elseif eax == SP_PROT_TLS1_2_SERVER
    mov [xcx].HTTP_CONN.dProto, HTTP_PROTO_TLS12
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     HttpsProtocol.OnHandshakeFailed
; Purpose:    The client doesn't speak TLS, wants another TLS version or refuses the certificate.
;             Closes the connection without a reset, so the client still gets the TLS alert.
;             If the certificate is not trusted, browsers refuse it on all connections they open in
;             parallel, except on those of a page whose warning the user accepted.
; Arguments:  Arg1: -> NetComConnection.
;             Arg2: Error code.
; Return:     Nothing.

Method HttpsProtocol.OnHandshakeFailed, uses xbx xdi xsi, pConnection:$ObjPtr(NetComConnection), dError:DWORD
  SetObject xsi
  mov xbx, pConnection
  mov xdi, [xbx].$Obj(NetComConnection).pData
  mov [xdi].HTTP_CONN.bClosing, TRUE
  mov eax, dError
  .if eax == SEC_E_CERT_UNKNOWN || eax == SEC_E_UNTRUSTED_ROOT || eax == SEC_E_CERT_EXPIRED
    OCall xsi.LogBegin, xbx, $OfsCStrA("(client does not trust the certificate)")
  .else
    OCall xsi.LogBegin, xbx, $OfsCStrA("(TLS handshake failed)")
  .endif
  OCall xsi.LogEnd, xbx, TRUE
  OCall xbx::NetComConnection.QueueDestroy
  OCall xbx::NetComConnection.Close, FALSE
MethodEnd

endif
