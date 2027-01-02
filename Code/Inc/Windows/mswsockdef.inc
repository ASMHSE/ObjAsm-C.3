;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\mswsockdef.h
;             Created on (UTC) 27/11/2026 12:29:07
;             Last modified on (UTC) 21/06/2021 15:58:10

ifndef _MSWSOCKDEF_
  _MSWSOCKDEF_ equ <>
  include winapifamily.inc
  if (_WIN32_WINNT ge 0600h)
    MSWSOCKDEF_INLINE equ <__inline>
    ;[...]
  endif
  ifndef ASSERT
    MSWSOCKDEF_ASSERT_UNDEFINED equ <>
    ASSERT macro exp
      exitm <(0)>
    endm
  endif
  ;[...]
  if (_WIN32_WINNT ge 0600h)
    ifdef _WS2DEF_
      externdef sockaddr_size:UCHAR
      SOCKADDR_SIZE proto WIN_STD_CALL_CONV :ADDRESS_FAMILY
      ScopeLevel proto WIN_STD_CALL_CONV :SCOPE_ID
    endif
    SIO_SET_COMPATIBILITY_MODE equ _WSAIOW(IOC_VENDOR, 300)
    WSA_COMPATIBILITY_BEHAVIOR_ID typedef SDWORD
    WsaBehaviorAll equ 0
    WsaBehaviorReceiveBuffering equ 1
    WsaBehaviorAutoTuning equ 2
    _WSA_COMPATIBILITY_BEHAVIOR_ID typedef WSA_COMPATIBILITY_BEHAVIOR_ID
    PWSA_COMPATIBILITY_BEHAVIOR_ID typedef ptr WSA_COMPATIBILITY_BEHAVIOR_ID
    WSA_COMPATIBILITY_MODE struct
      BehaviorId WSA_COMPATIBILITY_BEHAVIOR_ID ?
      TargetOsVersion ULONG ?
    WSA_COMPATIBILITY_MODE ends
    _WSA_COMPATIBILITY_MODE typedef WSA_COMPATIBILITY_MODE
    PWSA_COMPATIBILITY_MODE typedef ptr WSA_COMPATIBILITY_MODE
  endif
  RIO_BUFFERID typedef ptr RIO_BUFFERID_t
  PRIO_BUFFERID typedef ptr ptr RIO_BUFFERID_t
  RIO_CQ typedef ptr RIO_CQ_t
  PRIO_CQ typedef ptr ptr RIO_CQ_t
  RIO_RQ typedef ptr RIO_RQ_t
  PRIO_RQ typedef ptr ptr RIO_RQ_t
  RIORESULT struct
    Status LONG ?
    BytesTransferred ULONG ?
    SocketContext ULONGLONG ?
    RequestContext ULONGLONG ?
  RIORESULT ends
  _RIORESULT typedef RIORESULT
  PRIORESULT typedef ptr RIORESULT
  RIO_BUF struct
    BufferId RIO_BUFFERID ?
    Offset_ ULONG ?
    Length_ ULONG ?
  RIO_BUF ends
  _RIO_BUF typedef RIO_BUF
  PRIO_BUF typedef ptr RIO_BUF
  RIO_MSG_DONT_NOTIFY equ 00000001h
  RIO_MSG_DEFER equ 00000002h
  RIO_MSG_WAITALL equ 00000004h
  RIO_MSG_COMMIT_ONLY equ 00000008h
  RIO_INVALID_BUFFERID equ ((RIO_BUFFERID) 0FFFFFFFFh)
  RIO_INVALID_CQ equ ((RIO_CQ) 0)
  RIO_INVALID_RQ equ ((RIO_RQ) 0)
  RIO_MAX_CQ_SIZE equ 8000000h
  RIO_CORRUPT_CQ equ 0FFFFFFFFh
  RIO_CMSG_BUFFER struct
    TotalLength ULONG ?
  RIO_CMSG_BUFFER ends
  _RIO_CMSG_BUFFER typedef RIO_CMSG_BUFFER
  PRIO_CMSG_BUFFER typedef ptr RIO_CMSG_BUFFER
  RIO_CMSG_BASE_SIZE equ <WSA_CMSGHDR_ALIGN(sizeof(RIO_CMSG_BUFFER))>
  RIO_CMSG_FIRSTHDR macro buffer
    .err <RIO_CMSG_FIRSTHDR: C code, not translated>
    exitm <0>
  endm
  RIO_CMSG_NEXTHDR macro buffer, cmsg
    .err <RIO_CMSG_NEXTHDR: C code, not translated>
    exitm <0>
  endm
  ;[...]
  ifdef MSWSOCKDEF_ASSERT_UNDEFINED
  endif
endif
