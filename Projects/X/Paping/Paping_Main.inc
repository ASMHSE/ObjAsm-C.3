; ==================================================================================================
; Title:      Paping_Main.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Purpose:    ObjAsm Paping application object.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - The reason of a failed attempt or name lookup is shown.
;             This file must be saved with Windows-1252 encoding (format specifiers of WriteF).
; ==================================================================================================


PAPING_VERSION              textequ <1.5.5>
PAPING_AUTHOR               textequ <Mike Lovell>
PAPING_YEAR                 substr  BUILD_DATE_STR, 1, 4  ;Year of the build, like the original

;Results, also used as exit codes
RESULT_SUCCESS              equ   0
RESULT_CONNECT_FAILED       equ   1                     ;At least one attempt failed
RESULT_CANNOT_RESOLVE       equ   101
RESULT_GENERAL_FAILURE      equ   103
RESULT_INVALID_ARGUMENTS    equ   200

DEFAULT_TIMEOUT             equ   1000                  ;ms
PING_INTERVAL               equ   1000                  ;ms from one attempt to the next
WINSOCK_VERSION_22          equ   0202h
IOCTL_NONBLOCKING           equ   8004667Eh             ;FIONBIO, WinSock2.inc has no usable value

;Windows repeats a refused attempt for 2 seconds before it reports the refusal. With this setting it
;is reported at once. A silent host is given up after the time in wRtt, then Connect tries again.
IOCTL_INITIAL_RTO           equ   98000011h             ;SIO_TCP_INITIAL_RTO, since Windows 8
NO_SYN_RETRANSMISSIONS      equ   0FEh
INITIAL_RTO                 equ   3000                  ;ms, Windows accepts no longer time
INITIAL_RTO_PARAMETERS struct 2
  wRtt                WORD  ?
  bMaxRetransmissions BYTE  ?
INITIAL_RTO_PARAMETERS ends

HOST_NAME_CHARS             equ   1025

COLOR_STATS                 equ   FOREGROUND_INTENSE_CYAN
COLOR_SUCCESS               equ   FOREGROUND_INTENSE_GREEN
COLOR_ERROR                 equ   FOREGROUND_INTENSE_RED
COLOR_INFO                  equ   FOREGROUND_INTENSE_YELLOW

Object Application, ApplicationID, ConsoleApp           ;Console application
  RedefineMethod    Done
  RedefineMethod    Init,             POINTER
  RedefineMethod    Run
  StaticMethod      Attempt,          DWORD
  StaticMethod      Connect
  StaticMethod      ParseArguments
  StaticMethod      PrintColored,     DWORD
  StaticMethod      PrintError,       DWORD
  StaticMethod      PrintStats
  StaticMethod      PrintUsage
  StaticMethod      Resolve
  StaticMethod      UpdateStats

  DefineVariable    pCmdLine,         PSTRINGW, NULL    ;Copy of the command line
  DefineVariable    pArguments,       POINTER,  NULL    ;-> List of PSTRINGWs into pCmdLine
  DefineVariable    pDestination,     PSTRINGA, NULL    ;Host name or address of the command line
  DefineVariable    dPort,            DWORD,    0
  DefineVariable    dTimeout,         DWORD,    DEFAULT_TIMEOUT ;ms
  DefineVariable    dCount,           DWORD,    0       ;Number of attempts, <= 0: endless
  DefineVariable    dUseColor,        DWORD,    TRUE
  DefineVariable    dNetStarted,      DWORD,    FALSE   ;WSAStartup succeeded
  DefineVariable    dAddress,         DWORD,    0       ;IPv4 address in network byte order
  DefineVariable    dError,           DWORD,    0       ;WinSock error of the last failure
  DefineVariable    dExitCode,        DWORD,    RESULT_SUCCESS
  DefineVariable    dAttempts,        DWORD,    0
  DefineVariable    dConnects,        DWORD,    0
  DefineVariable    dFailures,        DWORD,    0
  DefineVariable    qStart,           QWORD,    0       ;Performance counter: first attempt started
  DefineVariable    qStop,            QWORD,    0       ;Performance counter: last attempt ended
  DefineVariable    r8Time,           REAL8,    0.0     ;Last connection time in ms
  DefineVariable    r8Minimum,        REAL8,    0.0
  DefineVariable    r8Maximum,        REAL8,    0.0
  DefineVariable    r8Total,          REAL8,    0.0
  DefineVariable    PrintLock,        CRITICAL_SECTION, {} ;Main thread and Ctrl+C handler
  DefineVariable    cAddress,         CHR,      16 dup(0)  ;IPv4 address as text
  DefineVariable    cHostName,        CHR,      HOST_NAME_CHARS + 1 dup(0) ;Name returned by the resolver
  DefineVariable    cBuffer,          CHR,      2048 dup(0) ;Text for PrintColored
ObjectEnd


.const
;"connect" is a text macro of WinSock2.inc, WriteF would replace it within the word "connection"
cTimesTitle CHRA  "Approximate connection times:", 0

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  StrToIntW
; Purpose:    Convert the beginning of a WIDE string to an integer like the C function atoi.
; Arguments:  Arg1: -> WIDE string.
; Return:     eax = Integer. Zero if there is no number, limited to the SDWORD range.
; Note:       dec2dwordW returns zero if other characters follow the number, atoi ignores them.

StrToIntW proc uses xbx, pString:PSTRINGW
  mov xcx, pString
  .while TRUE                                           ;Skip white space
    movzx edx, CHRW ptr [xcx]
    .break .if edx != ' ' && (edx < 9 || edx > 13)
    add xcx, sizeof(CHRW)
  .endw
  xor ebx, ebx                                          ;Sign
  .if edx == '-'
    inc ebx
    add xcx, sizeof(CHRW)
  .elseif edx == '+'
    add xcx, sizeof(CHRW)
  .endif
  xor eax, eax
  .while TRUE
    movzx edx, CHRW ptr [xcx]
    sub edx, '0'
    .break .if edx > 9
    .if eax > 214748364                                 ;The next digit exceeds 7FFFFFFFh
      mov eax, 7FFFFFFFh
      .break
    .endif
    lea eax, [xax + 4*xax]                              ;eax = 10*eax + digit
    lea eax, [xdx + 2*xax]
    .if eax > 7FFFFFFFh
      mov eax, 7FFFFFFFh
      .break
    .endif
    add xcx, sizeof(CHRW)
  .endw
  .if ebx != 0
    neg eax
  .endif
  ret
StrToIntW endp

; --------------------------------------------------------------------------------------------------
; Procedure:  IsOption
; Purpose:    Check if an argument is a given option.
; Arguments:  Arg1: -> Argument.
;             Arg2: -> Short option name.
;             Arg3: -> Long option name.
; Return:     eax = TRUE if the argument is this option, otherwise FALSE.

IsOption proc pArgument:PSTRINGW, pShortName:PSTRINGW, pLongName:PSTRINGW
  invoke StrCompW, pArgument, pShortName
  .if eax != 0
    invoke StrCompW, pArgument, pLongName
  .endif
  .if eax == 0
    inc eax                                             ;TRUE
  .else
    xor eax, eax                                        ;FALSE
  .endif
  ret
IsOption endp

; --------------------------------------------------------------------------------------------------
; Procedure:  CtrlHandler
; Purpose:    Show the statistics and end the program when Ctrl+C is pressed.
; Arguments:  Arg1: Control signal.
; Return:     eax = FALSE if the signal was not handled.
; Note:       Windows calls this procedure in a thread of its own. The lock is not released, so
;             the main thread can't print anything after the statistics.

CtrlHandler proc WIN_STD_CALL_CONV uses xbx, dCtrlType:DWORD
  .if dCtrlType == CTRL_C_EVENT
    lea xbx, $ObjTmpl(Application)
    invoke EnterCriticalSection, addr [xbx].$Obj(Application).PrintLock
    OCall xbx::Application.PrintStats
    invoke ExitProcess, [xbx].$Obj(Application).dExitCode
  .endif
  xor eax, eax                                          ;FALSE => default handling
  ret
CtrlHandler endp

; --------------------------------------------------------------------------------------------------
; Method:     Application.Attempt
; Purpose:    Try once to connect to the port and disconnect.
; Arguments:  Arg1: Time limit in ms.
; Return:     eax = Zero if succeeded, otherwise a WinSock error code.

Method Application.Attempt, uses xbx xdi xsi, dTimeLimit:DWORD
  local SockAddr:sockaddr_in, dMode:DWORD, dResult:DWORD, dSize:DWORD
  local ReadSet:fd_set, WriteSet:fd_set, ErrorSet:fd_set, TimeLimit:timeval
  local RtoParams:INITIAL_RTO_PARAMETERS

  SetObject xsi
  invoke socket, AF_INET, SOCK_STREAM, IPPROTO_TCP
  .if xax == INVALID_SOCKET
    invoke WSAGetLastError
    mov dResult, eax
  .else
    mov xbx, xax
    mov dMode, TRUE                                     ;connect returns at once
    invoke ioctlsocket, xbx, IOCTL_NONBLOCKING, addr dMode
    mov RtoParams.wRtt, INITIAL_RTO
    mov RtoParams.bMaxRetransmissions, NO_SYN_RETRANSMISSIONS
    invoke WSAIoctl, xbx, IOCTL_INITIAL_RTO, addr RtoParams, sizeof(INITIAL_RTO_PARAMETERS), \
                     NULL, 0, addr dSize, NULL, NULL    ;Not essential, the result is ignored

    lea xdi, SockAddr
    invoke MemZero, xdi, sizeof(sockaddr_in)
    mov SockAddr.sin_family, AF_INET
    mov eax, [xsi].dPort
    xchg al, ah                                         ;Network byte order
    mov SockAddr.sin_port, ax
    mov eax, [xsi].dAddress
    mov DWORD ptr SockAddr.sin_addr, eax

    mov ReadSet.fd_count, 1
    mov ReadSet.fd_array, xbx
    mov WriteSet.fd_count, 1
    mov WriteSet.fd_array, xbx
    mov ErrorSet.fd_count, 1                            ;Reports a failed attempt
    mov ErrorSet.fd_array, xbx

    mov eax, dTimeLimit                                 ;ms => seconds and microseconds
    xor edx, edx
    mov ecx, 1000
    div ecx
    mov TimeLimit.tv_sec, eax
    imul edx, edx, 1000
    mov TimeLimit.tv_usec, edx

    mov dResult, 0
    mov eax, DWORD ptr [xsi].qStart[0]                  ;Only the first attempt sets the start
    or eax, DWORD ptr [xsi].qStart[4]
    .if eax == 0
      invoke QueryPerformanceCounter, addr [xsi].qStart
    .endif
    invoke connect, xbx, xdi, sizeof(sockaddr_in)
    .if eax != 0
      invoke WSAGetLastError
      mov dResult, eax
      .if eax == WSAEWOULDBLOCK                         ;In progress
        invoke select, 0, addr ReadSet, addr WriteSet, addr ErrorSet, addr TimeLimit
        .if eax == 0
          mov dResult, WSAETIMEDOUT
        .elseif eax == SOCKET_ERROR
          invoke WSAGetLastError
          mov dResult, eax
        .else
          mov dResult, 0
          .if ErrorSet.fd_count != 0
            mov dSize, sizeof(dResult)
            invoke getsockopt, xbx, SOL_SOCKET, SO_ERROR, addr dResult, addr dSize
          .endif
        .endif
      .endif
    .endif
    invoke QueryPerformanceCounter, addr [xsi].qStop
    invoke closesocket, xbx
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Connect
; Purpose:    Connect to the port, measure the time and disconnect.
; Arguments:  None.
; Return:     eax = Zero if succeeded, otherwise a WinSock error code.
; Note:       r8Time is only changed if the connection succeeded.

Method Application.Connect, uses xbx xsi
  local qFrequency:QWORD, dThousand:DWORD
  local dResult:DWORD, r8Elapsed:REAL8

  SetObject xsi
  mov dThousand, 1000
  invoke QueryPerformanceFrequency, addr qFrequency
  mov DWORD ptr [xsi].qStart[0], 0
  mov DWORD ptr [xsi].qStart[4], 0
  mov ebx, [xsi].dTimeout                               ;ebx = remaining time in ms
  .while TRUE
    OCall xsi.Attempt, ebx
    mov dResult, eax
    fild [xsi].qStop
    fild [xsi].qStart
    fsubp st(1), st(0)
    fimul dThousand
    fild qFrequency
    fdivp st(1), st(0)
    fstp r8Elapsed
    .break .if dResult != WSAETIMEDOUT                  ;Connected or failed for another reason

    cvttsd2si eax, r8Elapsed                            ;Try again if there is time left
    mov ebx, [xsi].dTimeout
    .break .if eax >= ebx
    sub ebx, eax
  .endw
  .if dResult == 0
    movsd xmm0, r8Elapsed
    movsd [xsi].r8Time, xmm0
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Done
; Purpose:    Finalize the application.
; Arguments:  None.
; Return:     Nothing.

Method Application.Done, uses xsi
  SetObject xsi
  invoke SetConsoleCtrlHandler, offset CtrlHandler, FALSE
  .if [xsi].dNetStarted != FALSE
    invoke WSACleanup
    mov [xsi].dNetStarted, FALSE
  .endif
  .if [xsi].pDestination != NULL
    MemFree [xsi].pDestination
    mov [xsi].pDestination, NULL
  .endif
  .if [xsi].pArguments != NULL
    MemFree [xsi].pArguments
    mov [xsi].pArguments, NULL
  .endif
  invoke StrDisposeW, [xsi].pCmdLine
  mov [xsi].pCmdLine, NULL
  invoke DeleteCriticalSection, addr [xsi].PrintLock
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Init
; Purpose:    Initialize the application.
; Arguments:  Arg1: -> Owner.
; Return:     Nothing.

Method Application.Init, uses xsi, pOwner:POINTER
  SetObject xsi
  ACall xsi.Init, pOwner
  invoke InitializeCriticalSection, addr [xsi].PrintLock
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.ParseArguments
; Purpose:    Read the command line.
; Arguments:  None.
; Return:     eax = RESULT_SUCCESS or RESULT_INVALID_ARGUMENTS.

Method Application.ParseArguments, uses xbx xdi xsi
  local dArgCount:DWORD, dResult:DWORD, pValue:POINTER

  SetObject xsi
  mov dResult, RESULT_INVALID_ARGUMENTS
  invoke GetCommandLineW
  invoke StrNewW, xax                                   ;ParseCmdLineArgs writes into the string
  mov [xsi].pCmdLine, xax
  .if xax != NULL
    invoke ParseCmdLineArgs, xax
    mov [xsi].pArguments, xax
    mov dArgCount, ecx
  .endif
  .if [xsi].pArguments != NULL
    mov dResult, RESULT_SUCCESS
    mov ebx, 1                                          ;Skip the program name
    .while ebx < dArgCount
      mov xdi, [xsi].pArguments
      mov xdi, [xdi + xbx*sizeof(POINTER)]              ;xdi -> Argument

      mov pValue, NULL                                  ;Options followed by a number
      invoke IsOption, xdi, $OfsCStrW("-p"), $OfsCStrW("--port")
      .if eax != FALSE
        lea xax, [xsi].dPort
        mov pValue, xax
      .endif
      invoke IsOption, xdi, $OfsCStrW("-c"), $OfsCStrW("--count")
      .if eax != FALSE
        lea xax, [xsi].dCount
        mov pValue, xax
      .endif
      invoke IsOption, xdi, $OfsCStrW("-t"), $OfsCStrW("--timeout")
      .if eax != FALSE
        lea xax, [xsi].dTimeout
        mov pValue, xax
      .endif

      .if pValue != NULL
        inc ebx
        .if ebx >= dArgCount                            ;The number is missing
          mov dResult, RESULT_INVALID_ARGUMENTS
          .break
        .endif
        mov xdi, [xsi].pArguments
        mov xdi, [xdi + xbx*sizeof(POINTER)]
        invoke StrToIntW, xdi
        mov xcx, pValue
        mov DWORD ptr [xcx], eax
      .else
        invoke StrCompW, xdi, $OfsCStrW("--nocolor")
        .if eax == 0
          mov [xsi].dUseColor, FALSE
        .elseif [xsi].pDestination == NULL
          invoke StrLengthW, xdi
          inc eax                                       ;Room for the ZTC
          MemAlloc eax
          .if xax == NULL
            mov dResult, RESULT_INVALID_ARGUMENTS
            .break
          .endif
          mov [xsi].pDestination, xax
          invoke StrW2StrA, xax, xdi
        .else                                           ;Only one destination is allowed
          mov dResult, RESULT_INVALID_ARGUMENTS
          .break
        .endif
      .endif
      inc ebx
    .endw
  .endif

  .if sdword ptr [xsi].dPort <= 0 || sdword ptr [xsi].dTimeout <= 0 || [xsi].pDestination == NULL
    mov dResult, RESULT_INVALID_ARGUMENTS
  .endif
  mov eax, dResult
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintColored
; Purpose:    Print the text in cBuffer. The parts between two "$" characters are colored.
; Arguments:  Arg1: Color.
; Return:     Nothing.
; Note:       cBuffer is changed.

Method Application.PrintColored, uses xbx xdi xsi, dColor:DWORD
  local dColored:DWORD

  SetObject xsi
  mov dColored, FALSE
  lea xdi, [xsi].cBuffer                                ;xdi -> Begin of the current part
  mov xbx, xdi
  .while TRUE
    mov al, [xbx]
    .if al == 0
      OCall xsi.Print, xdi
      .break
    .endif
    .if al == '$'
      mov CHR ptr [xbx], 0
      OCall xsi.Print, xdi
      lea xdi, [xbx + sizeof(CHR)]
      xor dColored, TRUE
      ;A redirected output has no colors, as SetColor always changes the console
      .ifBitClr [xsi].dFlags, CAF_REDIRECTED
        .if [xsi].dUseColor != FALSE
          .if dColored != FALSE
            mov eax, dColor
          .else
            movzx eax, [xsi].wOrgAttributes
          .endif
          OCall xsi.SetColor, ax
        .endif
      .endif
    .endif
    add xbx, sizeof(CHR)
  .endw
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintError
; Purpose:    Print the reason of a failure.
; Arguments:  Arg1: WinSock error code.
; Return:     Nothing.
; Note:       Names of WinSock procedures like "connect" are text macros. WriteF would replace them
;             within the texts, so don't use them in lower case.

Method Application.PrintError, uses xdi xsi, dError:DWORD
  SetObject xsi
  lea xdi, [xsi].cBuffer
  mov eax, dError
  .if eax == WSAETIMEDOUT
    WriteF xdi, "$Connection timed out$ (no answer: host down or port blocked by a firewall)\n"
  .elseif eax == WSAECONNREFUSED
    WriteF xdi, "$Connection refused$ (host is up, but the port is closed)\n"
  .elseif eax == WSAEHOSTUNREACH
    WriteF xdi, "$Host unreachable$ (no route to this host)\n"
  .elseif eax == WSAENETUNREACH
    WriteF xdi, "$Network unreachable$ (no route to this network)\n"
  .elseif eax == WSAEADDRNOTAVAIL
    WriteF xdi, "$Invalid address or port$\n"
  .elseif eax == WSAEACCES
    WriteF xdi, "$Access denied$ (blocked on this computer, e.g. by its firewall)\n"
  .elseif eax == WSAHOST_NOT_FOUND
    WriteF xdi, "$Cannot resolve host$ (unknown name)\n"
  .elseif eax == WSANO_DATA
    WriteF xdi, "$Cannot resolve host$ (the name has no IPv4 address)\n"
  .elseif eax == WSATRY_AGAIN || eax == WSANO_RECOVERY
    WriteF xdi, "$Cannot resolve host$ (no valid answer from the DNS server)\n"
  .else
    WriteF xdi, "$General failure$ (Windows error 各D: 名E)\n", dError, dError
  .endif
  OCall xsi.PrintColored, COLOR_ERROR
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintStats
; Purpose:    Print the statistics.
; Arguments:  None.
; Return:     Nothing.

Method Application.PrintStats, uses xdi xsi
  local r8FailPercent:REAL8, r8Average:REAL8, dHundred:DWORD

  SetObject xsi
  fldz
  fst r8FailPercent
  fstp r8Average
  .if [xsi].dAttempts != 0
    mov dHundred, 100
    fild [xsi].dFailures
    fidiv [xsi].dAttempts
    fimul dHundred
    fstp r8FailPercent
    fld [xsi].r8Total
    fidiv [xsi].dAttempts                               ;Failed attempts count too, see Paping.asm
    fstp r8Average
  .endif

  lea xdi, [xsi].cBuffer
  WriteF xdi, "\nConnection statistics:\n\tAttempted = $各D$, Connected = $各D$, ", \
              [xsi].dAttempts, [xsi].dConnects
  WriteF xdi, "Failed = $各D$ ($刎2%$)\n", [xsi].dFailures, r8FailPercent
  WriteF xdi, "吁A\n\tMinimum = $刎2ms$, ", addr cTimesTitle, [xsi].r8Minimum
  WriteF xdi, "Maximum = $刎2ms$, Average = $刎2ms$\n\n", [xsi].r8Maximum, r8Average
  OCall xsi.PrintColored, COLOR_STATS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.PrintUsage
; Purpose:    Print the command line options.
; Arguments:  None.
; Return:     Nothing.

Method Application.PrintUsage, uses xdi xsi
  SetObject xsi
  lea xdi, [xsi].cBuffer
  WriteF xdi, "Syntax: Paping [options] destination\n\nOptions:\n"
  WriteF xdi, " -?, --help\tdisplay usage\n"
  WriteF xdi, " -p, --port N\tset TCP port N (required)\n"
  WriteF xdi, "     --nocolor\tDisable color output\n"
  WriteF xdi, " -t, --timeout\ttimeout in milliseconds (default 1000)\n"
  WriteF xdi, " -c, --count N\tset number of checks to N\n\n"
  OCall xsi.Print, addr [xsi].cBuffer
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Resolve
; Purpose:    Start WinSock and get name and IPv4 address of the destination.
; Arguments:  None.
; Return:     eax = RESULT_xxx.

Method Application.Resolve, uses xbx xsi
  local WsaInfo:WSADATA

  SetObject xsi
  invoke WSAStartup, WINSOCK_VERSION_22, addr WsaInfo
  .if eax != 0
    mov [xsi].dError, eax
    mov eax, RESULT_GENERAL_FAILURE
    ExitMethod
  .endif
  mov [xsi].dNetStarted, TRUE

  invoke gethostbyname, [xsi].pDestination
  .if xax == NULL
    invoke WSAGetLastError
    mov [xsi].dError, eax
    mov eax, RESULT_CANNOT_RESOLVE
    ExitMethod
  .endif
  mov xbx, xax
  mov xcx, [xbx].hostent.h_addr_list
  mov xcx, [xcx]                                        ;-> First address
  mov eax, DWORD ptr [xcx]
  mov [xsi].dAddress, eax
  invoke StrCCopyA, addr [xsi].cHostName, [xbx].hostent.h_name, HOST_NAME_CHARS

  lea xbx, [xsi].cAddress                               ;Address as text
  WriteF xbx, "各B.各B.各B.各B", BYTE ptr [xsi].dAddress[0], BYTE ptr [xsi].dAddress[1], \
              BYTE ptr [xsi].dAddress[2], BYTE ptr [xsi].dAddress[3]
  mov eax, RESULT_SUCCESS
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.Run
; Purpose:    Execute the application.
; Arguments:  None.
; Return:     eax = Exit code.

Method Application.Run, uses xbx xdi xsi
  local dResult:DWORD

  SetObject xsi
  lea xdi, [xsi].cBuffer
% WriteF xdi, "Paping v&PAPING_VERSION& - Copyright (c) &PAPING_YEAR& &PAPING_AUTHOR&\n\n"
  OCall xsi.Print, addr [xsi].cBuffer

  OCall xsi.ParseArguments
  .if eax != RESULT_SUCCESS
    OCall xsi.PrintUsage
    mov eax, RESULT_INVALID_ARGUMENTS
    ExitMethod
  .endif

  OCall xsi.Resolve
  .if eax != RESULT_SUCCESS
    mov dResult, eax
    OCall xsi.PrintError, [xsi].dError
    mov eax, dResult
    ExitMethod
  .endif

  lea xdi, [xsi].cBuffer
  invoke StrCompA, [xsi].pDestination, addr [xsi].cHostName
  .if eax == 0                                          ;The destination is an IP address
    WriteF xdi, "Connecting to $吁A$ on $TCP 吁D$:\n\n", addr [xsi].cHostName, [xsi].dPort
  .else
    WriteF xdi, "Connecting to $吁A$ [$吁A$] on $TCP 吁D$:\n\n", \
                addr [xsi].cHostName, addr [xsi].cAddress, [xsi].dPort
  .endif
  OCall xsi.PrintColored, COLOR_INFO

  invoke SetConsoleCtrlHandler, offset CtrlHandler, TRUE

  xor ebx, ebx                                          ;Attempt counter
  .while sdword ptr [xsi].dCount <= 0 || ebx < [xsi].dCount
    OCall xsi.Connect
    mov dResult, eax

    invoke EnterCriticalSection, addr [xsi].PrintLock
    inc [xsi].dAttempts
    .if dResult == 0
      OCall xsi.UpdateStats
      lea xdi, [xsi].cBuffer
      WriteF xdi, "Connected to $吁A$: time=$刎2ms$ protocol=$TCP$ port=$吁D$\n", \
                  addr [xsi].cAddress, [xsi].r8Time, [xsi].dPort
      OCall xsi.PrintColored, COLOR_SUCCESS
    .else
      mov [xsi].dExitCode, RESULT_CONNECT_FAILED
      inc [xsi].dFailures
      OCall xsi.PrintError, dResult
    .endif
    invoke LeaveCriticalSection, addr [xsi].PrintLock

    cvttsd2si eax, [xsi].r8Time                         ;Wait for the rest of the interval
    .if eax < PING_INTERVAL
      mov ecx, PING_INTERVAL
      sub ecx, eax
      invoke Sleep, ecx
    .endif
    inc ebx
  .endw

  invoke EnterCriticalSection, addr [xsi].PrintLock     ;Ctrl+C must not print them again
  OCall xsi.PrintStats
  invoke SetConsoleCtrlHandler, offset CtrlHandler, FALSE
  invoke LeaveCriticalSection, addr [xsi].PrintLock
  mov eax, [xsi].dExitCode
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     Application.UpdateStats
; Purpose:    Add a successful connection to the statistics.
; Arguments:  None.
; Return:     Nothing.
; Note:       dAttempts already includes this connection.

Method Application.UpdateStats
  SetObject xcx
  inc [xcx].dConnects
  movsd xmm0, [xcx].r8Time
  movsd xmm1, [xcx].r8Total
  addsd xmm1, xmm0
  movsd [xcx].r8Total, xmm1
  .if [xcx].dAttempts == 1
    movsd [xcx].r8Minimum, xmm0
    movsd [xcx].r8Maximum, xmm0
  .else
    movsd xmm1, [xcx].r8Minimum
    minsd xmm1, xmm0
    movsd [xcx].r8Minimum, xmm1
    maxsd xmm0, [xcx].r8Maximum
    movsd [xcx].r8Maximum, xmm0
  .endif
MethodEnd
