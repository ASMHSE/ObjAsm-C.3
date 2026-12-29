; ==================================================================================================
; Title:      IcmpManager.inc
; Author:     G. Friedrich
; Version:    C.2.0
; Purpose:    ObjAsm support of IcmpManager objects.
; Notes:      Version C.2.0, December 2022
;               - Initial release.
;               - Alternative implementation to IcmpSendEcho API (icmpapi.h).
; Links:      https://learn.microsoft.com/en-us/windows/win32/winsock/tcp-ip-raw-sockets-2
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Object:     IcmpManager
; Purpose:    Implement "Ping" and "Trace" OS commands using the IcmpSendEcho API.

;             Ping and Trace run in a worker thread (Start). Each output line is posted to hNotify
;             as WM_ICMP_OUTPUT (lParam -> ANSI string, the receiver must dispose it with StrDisposeA).
;             When the worker finishes, WM_ICMP_DONE is posted and the receiver must call Stop.

WM_ICMP_OUTPUT    equ   WM_APP + 1
WM_ICMP_DONE      equ   WM_APP + 2

ICMP_CMD_PING     equ   1
ICMP_CMD_TRACE    equ   2

Object IcmpManager, 0, Primer
  RedefineMethod    Done
  VirtualMethod     Output,         PSTRINGA
  VirtualMethod     Cancel
  VirtualMethod     Ping
  VirtualMethod     SetDstFromIPv4, PSTRINGA
  VirtualMethod     SetDstFromURL,  PSTRINGA
  VirtualMethod     Start,          DWORD
  VirtualMethod     Stop
  VirtualMethod     Trace

  DefineVariable    DstAddr,        SOCKADDR_IN,  {AF_INET}
  DefineVariable    dTimeout,       DWORD,        1000          ;IcmpSendEcho Timeout (ms)
  DefineVariable    hNotify,        HWND,         0             ;Receiver of the WM_ICMP_xxx messages
  DefineVariable    hThread,        HANDLE,       0             ;Worker thread
  DefineVariable    dCommand,       DWORD,        0             ;ICMP_CMD_xxx
  DefineVariable    dStop,          DWORD,        FALSE         ;Stop request for the worker
  DefineVariable    dResolveNames,  DWORD,        TRUE          ;Trace: look up the hop host names
ObjectEnd


; --------------------------------------------------------------------------------------------------

if IMPLEMENT

IPv4Header struc                  ;Internet Protocol Header (size = 20)
  byVerLen      BYTE  ?           ;Version (4) and Header Length (5 => 20 BYTEs)
  byTos         BYTE  ?
  nTotalLength  WORD  ?           ;Total packet length (IPv4Header + ICMPv4Header + Payload)
  nId           WORD  ?
  nOffset       WORD  ?
  byTtl         BYTE  ?           ;“TTL”, or “time to live” (default ~ 128)
  byProtocol    BYTE  ?           ;1 = ICMP
  nChecksum     WORD  ?
  nSrcAddr      DWORD ?
  nDestAddr     DWORD ?
IPv4Header ends

ICMPv4Header struc                ;Internet Control Message Protocol (size = 8)
  byType        BYTE  ?
  byCode        BYTE  ?
  nChecksum     WORD  ?
  nId           WORD  ?           ;Unique ID on this system (e.g.: the application's process ID)
  nSequence     WORD  ?
ICMPv4Header ends

DEFAULT_MTU       equ   1500      ;Maximum Transmission Unit
TRACE_MAX_HOPS    equ   30        ;Same default as tracert
SEND_PAYLOAD_SIZE equ   32        ;The message size that the ICMP echo request should carry with it
RECV_PAYLOAD_SIZE equ   DEFAULT_MTU - sizeof(IPv4Header) - sizeof(ICMPv4Header)

IcmpReplayBuffer struct
            ICMP_ECHO_REPLY   {}
  Payload   BYTE              RECV_PAYLOAD_SIZE dup(?)
IcmpReplayBuffer ends

HopInfo struc
  dRoundTripTime    DWORD     3 dup(?)
  pHostName         PSTRINGA  ?
HopInfo ends

; --------------------------------------------------------------------------------------------------
; Macro:      CheckSockError
; Purpose:    Helper macro to display an WSA error.
; Arguments:  Arg1: Text to display

DbgSockError macro WarningText:req, InfoText, Dest
  local MsgBuffer

  $$Buffersize = 1024
  .data?
    MsgBuffer CHR $$Buffersize dup(?)
  % .code ??MtdSeg
  if DEBUGGING
    DbgSaveContext
    DbgSetDestWnd Dest
    invoke DbgOutText, $OfsCStr($Esc(<WarningText>)), DbgColorWarning, DbgColorBackground, \
                        DBG_EFFECT_NORMAL, ??DbgDstWnd
    invoke WSAGetLastError
    mov esi, eax
    mov xdi, offset MsgBuffer                           ;;Get a POINTER to the output buffer
    WriteF xdi, " - WSA error code: ¦UD = ", esi
    invoke StrEnd, xdi
    mov xdx, xax
    add xax, $$Buffersize
    sub xax, xdi
    invoke NetErr2Str, esi, xdx, eax                    ;;Get the error message
    invoke DbgOutText, xdi, DbgColorWarning, DbgColorBackground, DBG_EFFECT_NORMAL, ??DbgDstWnd
    DbgShowTxtInfo InfoText, ??DbgDstWnd
    DbgShowSrcInfo ??DbgDstWnd
    DbgLoadContext
  endif
endm

CheckSockError macro WarningText:req, InfoText, Dest
  if DEBUGGING
    .if eax == SOCKET_ERROR
      DbgSockError WarningText, InfoText, Dest
    .endif
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $NetworkAddressIPv4
; Purpose:    Convert a string to an IPv4 network address (network byte order = big endian).
; Arguments:  Arg1: String (aaa.bbb.ccc.ddd).

$NetworkAddressIPv4 macro Address:req
  $$Addr = 0
  $$Pos1 = 1
  $$Multiplier = 1
  repeat 3
    $$Pos2 InStr $$Pos1, <Address>, <.>
    $$Addr = $$Addr + $$Multiplier * @SubStr(<&Address>, $$Pos1, $$Pos2 - $$Pos1)
    $$Pos1 = $$Pos2 + 1
    $$Multiplier = 256*$$Multiplier
  endm
  $$Addr = $$Addr + $$Multiplier*@SubStr(<&Address>, $$Pos1)
  %exitm <$$Addr>
endm

; --------------------------------------------------------------------------------------------------
;Checksum for ICMP is calculated in the same way as for
;IP header
;This code was taken from: http://www.netfor2.com/ipsum.htm

CalcChecksum proc uses xbx pBuffer:POINTER, dLen:DWORD
  ;Make WORDs out of every two adjacent BYTEs in the packet and add them up
  ?mov xcx, pBuffer
  ?mov edx, dLen
  xor eax, eax
  test edx, edx
  .while !ZERO?
    movzx ebx, WORD ptr [xcx]
    xchg bl, bh
    add xcx, sizeof(WORD)
    add eax, ebx
    sub edx, sizeof(WORD)                               ;Buffersize is always multiple of 2
  .endw

  ;Take only 16 bits out of the 32-bit sum and add up the carries
  .repeat
    mov ecx, eax
    shr ecx, 16
    .break .if ZERO?
    and eax, 0FFFFh
    add eax, ecx
  .until FALSE

  ;One's complement the result
  not eax
  xchg al, ah                                           ;Convert to network byte order (BE)
  and eax, 0FFFFh
  ret
CalcChecksum endp

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Output
; Purpose:    Append a line of text to the output window.
; Arguments:  Arg1: -> ANSI string without line break.
; Return:     Nothing.

Method IcmpManager.Output, uses xbx xsi, pText:PSTRINGA
  SetObject xsi
  .if [xsi].hNotify != 0
    mov xbx, $invoke(StrNewA, pText)                    ;Disposed by the receiver
    .if xbx != NULL
      invoke PostMessage, [xsi].hNotify, WM_ICMP_OUTPUT, 0, xbx
      .if eax == 0
        invoke StrDisposeA, xbx
      .endif
    .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Procedure:  IcmpWorker
; Purpose:    Worker thread procedure. Runs Ping or Trace and posts WM_ICMP_DONE.
; Arguments:  Arg1: -> IcmpManager.
; Return:     eax = 0.

IcmpWorker proc uses xsi pIcmpMgr:POINTER
  mov xsi, pIcmpMgr
  .if [xsi].$Obj(IcmpManager).dCommand == ICMP_CMD_TRACE
    OCall xsi::IcmpManager.Trace
  .else
    OCall xsi::IcmpManager.Ping
  .endif
  invoke PostMessage, [xsi].$Obj(IcmpManager).hNotify, WM_ICMP_DONE, 0, 0
  xor eax, eax
  ret
IcmpWorker endp

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Cancel
; Purpose:    Ask a running worker to stop, without waiting. WM_ICMP_DONE follows when it has ended.
; Arguments:  None.
; Return:     Nothing.

Method IcmpManager.Cancel, uses xsi
  SetObject xsi
  .if [xsi].hThread != 0
    mov [xsi].dStop, TRUE                               ;Checked by Trace before each attempt
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Done
; Purpose:    Finalize the object. A running worker is stopped first.
; Arguments:  None.
; Return:     Nothing.

Method IcmpManager.Done, uses xsi
  SetObject xsi
  OCall xsi.Stop
  ACall xsi.Done
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Start
; Purpose:    Start Ping or Trace in a worker thread.
; Arguments:  Arg1: ICMP_CMD_PING or ICMP_CMD_TRACE.
; Return:     eax = TRUE if the worker was started, otherwise FALSE (e.g. one is still running).

Method IcmpManager.Start, uses xsi, dCommand:DWORD
  SetObject xsi
  .if [xsi].hThread == 0
    m2m [xsi].dCommand, dCommand, eax
    mov [xsi].dStop, FALSE
    invoke CreateThread, NULL, 0, offset IcmpWorker, xsi, 0, NULL
    mov [xsi].hThread, xax
    .if xax != 0
      mov eax, TRUE
    .endif
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Stop
; Purpose:    Ask the worker to stop, wait for it and release the thread HANDLE.
;             Also called after WM_ICMP_DONE, when the worker has already ended.
; Arguments:  None.
; Return:     Nothing.

Method IcmpManager.Stop, uses xsi
  SetObject xsi
  .if [xsi].hThread != 0
    mov [xsi].dStop, TRUE                               ;Checked by Trace before each hop
    invoke WaitForSingleObject, [xsi].hThread, 10000    ;1 hop = 3 timeouts + host name lookup
    invoke CloseHandle, [xsi].hThread
    mov [xsi].hThread, 0
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Ping
; Purpose:    Send a Ping.
; Arguments:  None.
; Return:     eax = RoundTripTime in ms or -1 if a timeout or an error occurs.

Method IcmpManager.Ping, uses xbx xdi xsi
  local hIcmp:HANDLE, Options:IP_OPTION_INFORMATION
  local SendBuffer[SEND_PAYLOAD_SIZE]:BYTE, RecvBuffer:IcmpReplayBuffer
  local cLine[256]:CHRA

  DbgLine
  SetObject xsi
  mov hIcmp, $invoke(IcmpCreateFile)
  .if hIcmp == INVALID_HANDLE_VALUE
    DbgWarning "IcmpCreateFile failed"
    mov eax, -1
  .else
  FillStringA SendBuffer, <abcdefghijklmnopqrstuvwabcdefghi> ;Fill payload
  mov Options.Ttl, 128                                  ;OS ping default value is 128
  mov Options.Tos, 0
  mov Options.Flags, 0
  mov Options.OptionsSize, 0
  mov Options.OptionsData, NULL
  invoke IcmpSendEcho, hIcmp, [xsi].DstAddr.sin_addr.S_un.S_addr, \
                       addr SendBuffer, sizeof(SendBuffer), \
                       addr Options, addr RecvBuffer, sizeof(RecvBuffer), [xsi].dTimeout
  .if eax == 0                                          ;RecvBuffer was not filled
    mov RecvBuffer.Status, IP_REQ_TIMED_OUT
  .endif
  lea xdi, [xsi].DstAddr.sin_addr
  lea xbx, cLine
  .if RecvBuffer.Status != IP_SUCCESS
    mov RecvBuffer.RoundTripTime, -1
    WriteFNA xbx, lengthof cLine, "Ping ¦V4: no reply (status ¦UD)", xdi, RecvBuffer.Status
  .else
    WriteFNA xbx, lengthof cLine, "Ping ¦V4: reply in ¦UD ms", xdi, RecvBuffer.RoundTripTime
  .endif
  OCall xsi.Output, addr cLine
  invoke IcmpCloseHandle, hIcmp
  mov eax, RecvBuffer.RoundTripTime
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.Trace
; Purpose:    Trace possible routes (paths) and measuring transit delays of packets across an
;             Internet Protocol (IP) network.
; Arguments:  Arg1: -> URL string.
; Return:     eax = 1 if succeeded, otherwise 0.
; Links:      https://en.wikipedia.org/wiki/Traceroute

Method IcmpManager.Trace, uses xbx xdi xsi
  local hIcmp:HANDLE, HI:HopInfo, Options:IP_OPTION_INFORMATION
  local SendBuffer[SEND_PAYLOAD_SIZE]:BYTE, RecvBuffer:IcmpReplayBuffer
  local dHopStatus:DWORD, dHopAddr:DWORD, cLine[256]:CHRA

  DbgLine
  SetObject xsi
  mov hIcmp, $invoke(IcmpCreateFile)
  .if hIcmp == INVALID_HANDLE_VALUE
    DbgWarning "IcmpCreateFile failed"
    xor eax, eax
  .else
  FillStringA SendBuffer, <abcdefghijklmnopqrstuvwabcdefghi> ;Fill payload
  mov HI.HopInfo.pHostName, NULL
  mov Options.Ttl, 1
  mov Options.Tos, 0
  mov Options.Flags, 0
  mov Options.OptionsSize, 0
  mov Options.OptionsData, NULL
  lea xdi, [xsi].DstAddr.sin_addr
  lea xbx, cLine
  WriteFNA xbx, lengthof cLine, "Trace route to ¦V4 (max. 30 hops):", xdi
  OCall xsi.Output, addr cLine
  lea xdi, dHopAddr

  .repeat
    .break .if [xsi].dStop != FALSE                     ;Stop requested (window closing)
    xor ebx, ebx
    mov HI.pHostName, NULL
    mov dHopAddr, 0
    mov dHopStatus, IP_REQ_TIMED_OUT
    .while ebx < 3                                        ;3 attempts
      .break .if [xsi].dStop != FALSE
      invoke IcmpSendEcho, hIcmp, [xsi].DstAddr.sin_addr.S_un.S_addr, \
                           addr SendBuffer, sizeof(SendBuffer), \
                           addr Options, addr RecvBuffer, sizeof(RecvBuffer), [xsi].dTimeout
      .if eax == 0                                      ;RecvBuffer was not filled
        mov RecvBuffer.Status, IP_REQ_TIMED_OUT
      .endif
      mov eax, RecvBuffer.Status
      .if eax == IP_SUCCESS
        mov dHopStatus, eax                             ;Destination reached
      .elseif eax == IP_TTL_EXPIRED_TRANSIT
        .if dHopStatus != IP_SUCCESS
          mov dHopStatus, eax
        .endif
      .elseif eax == IP_DEST_NET_UNREACHABLE || eax == IP_DEST_HOST_UNREACHABLE
        .if dHopStatus == IP_REQ_TIMED_OUT
          mov dHopStatus, eax
        .endif
      .endif
      .if eax == IP_TTL_EXPIRED_TRANSIT || eax == IP_SUCCESS
        m2m dHopAddr, RecvBuffer.Address, ecx
        .if HI.pHostName == NULL && [xsi].dStop == FALSE && [xsi].dResolveNames != FALSE
          invoke gethostbyaddr, addr RecvBuffer.Address, 4, AF_INET
          .if xax != NULL
            mov HI.HopInfo.pHostName, $invoke(StrNewA, [xax].hostent.h_name)
          .endif
        .endif
        mov eax, RecvBuffer.RoundTripTime
      .else
        mov eax, -1
      .endif
      mov HI.dRoundTripTime[xbx*sizeof(DWORD)], eax
      inc ebx
    .endw
    .if [xsi].dStop != FALSE                            ;Stopped during this hop => no output
      .if HI.pHostName != NULL
        invoke StrDispose, HI.pHostName
      .endif
      .break
    .endif
    .if HI.pHostName == NULL
      .if dHopAddr == 0
        mov HI.pHostName, $invoke(StrNew, $OfsCStrA("No response"))
      .elseif [xsi].dResolveNames == FALSE
        mov HI.pHostName, $invoke(StrNew, $OfsCStrA("-"))   ;Host name lookup is off
      .else
        mov HI.pHostName, $invoke(StrNew, $OfsCStrA("(no host name)"))
      .endif
    .endif
    lea xbx, cLine
    .if dHopAddr != 0
      WriteFNA xbx, lengthof cLine, "Hop ¦UB: ¦SD/¦SD/¦SD ms ¦AT¦V4 ¦AT¦SA", Options.Ttl, \
                HI.dRoundTripTime[0], HI.dRoundTripTime[4], HI.dRoundTripTime[8], \
                22, xdi, 40, HI.HopInfo.pHostName
    .else                                               ;No hop address, don't show stale data
      WriteFNA xbx, lengthof cLine, "Hop ¦UB: ¦SD/¦SD/¦SD ms ¦AT* ¦AT¦SA", Options.Ttl, \
                HI.dRoundTripTime[0], HI.dRoundTripTime[4], HI.dRoundTripTime[8], \
                22, 40, HI.HopInfo.pHostName
    .endif
    OCall xsi.Output, addr cLine

;    DbgWriteF ,, "Hop ¦UD: ¦SD/¦SD/¦SD ms ¦AT¦V6 ¦AT¦SA", Options.Ttl, \
;              HI.dRoundTripTime[0], HI.dRoundTripTime[4], HI.dRoundTripTime[8], \
;              22, xdi, 64, HI.HopInfo.pHostName

    invoke StrDispose, HI.pHostName
    .break .if dHopStatus == IP_SUCCESS                 ;Destination reached
    .break .if dHopStatus == IP_DEST_NET_UNREACHABLE
    .break .if dHopStatus == IP_DEST_HOST_UNREACHABLE
    inc Options.Ttl                                     ;Add one Hop more
  .until Options.Ttl > TRACE_MAX_HOPS                   ;Ttl is a BYTE, never let it wrap

  invoke IcmpCloseHandle, hIcmp
  .if [xsi].dStop != FALSE
    OCall xsi.Output, $OfsCStrA("Trace stopped.")
  .elseif dHopStatus == IP_SUCCESS
    OCall xsi.Output, $OfsCStrA("Trace complete.")
  .elseif dHopStatus == IP_TTL_EXPIRED_TRANSIT || dHopStatus == IP_REQ_TIMED_OUT
    OCall xsi.Output, $OfsCStrA("Hop limit reached, destination not reached.")
  .else
    OCall xsi.Output, $OfsCStrA("Destination unreachable.")
  .endif
  xor eax, eax
  .if dHopStatus == IP_SUCCESS
    inc eax
  .endif
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.SetDstFromIPv4
; Purpose:    Set the destination address from an IPv4 string.
; Arguments:  Arg1: -> String in the format xxx.xxx.xxx.xxx
; Return:     eax = 1 if succeeded, otherwise 0.

Method IcmpManager.SetDstFromIPv4, uses xsi, pIpStr:PSTRINGA
  SetObject xsi
  invoke inet_addr, pIpStr
  .if eax != INADDR_NONE
    mov [xsi].DstAddr.sin_addr.S_un.S_addr, eax
    mov eax, 1
  .else
    xor eax, eax
  .endif
MethodEnd

; --------------------------------------------------------------------------------------------------
; Method:     IcmpManager.SetDstFromURL
; Purpose:    Set the destination address from an URL string.
; Arguments:  Arg1: -> URL ANSI string (e.g. www.google.com).
; Return:     eax = 1 if succeeded, otherwise 0.

Method IcmpManager.SetDstFromURL, uses xsi, pUrlStr:PSTRINGA
  SetObject xsi
  invoke gethostbyname, pUrlStr                         ;xax -> hostent
  .if xax != NULL
    mov xdx, [xax].hostent.h_addr_list                  ;xdx -> first IP address POINTER
    mov xax, [xdx]                                      ;xax -> first IP address
    mov ecx, [xax]
    mov [xsi].DstAddr.sin_addr.S_un.S_addr, ecx
    mov eax, 1
  .else
    xor eax, eax
  .endif
MethodEnd

endif
