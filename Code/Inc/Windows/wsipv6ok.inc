;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\um\wsipv6ok.h
;             Created on (UTC) 27/11/2026 12:29:35
;             Last modified on (UTC) 21/06/2021 16:00:34

ifndef _WSIPV6OK_
  _WSIPV6OK_ equ <>
  include winapifamily.inc
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
    ifdef IPV6STRICT
      include ws2tcpip.inc
      include wspiapi.inc
      ifndef AF_INET
      AF_INET equ <AF_INET_IPV6INCOMPATIBLE>
      endif
      ifndef PF_INET
      PF_INET equ <PF_INET_IPV6INCOMPATIBLE>
      endif
      ifndef in_addr
      in_addr equ <in_addr_IPV6INCOMPATIBLE>
      endif
      ifndef IN_ADDR
      IN_ADDR equ <IN_ADDR_IPV6INCOMPATIBLE>
      endif
      ifndef PIN_ADDR
      PIN_ADDR equ <PIN_ADDR_IPV6INCOMPATIBLE>
      endif
      ifndef LPIN_ADDR
      LPIN_ADDR equ <LPIN_ADDR_IPV6INCOMPATIBLE>
      endif
      IPAddr equ <IPAddr_IPV6INCOMPATIBLE>
      ifndef sockaddr_in
      sockaddr_in equ <sockaddr_in_IPV6INCOMPATIBLE>
      endif
      ifndef SOCKADDR_IN
      SOCKADDR_IN equ <SOCKADDR_IN_IPV6INCOMPATIBLE>
      endif
      ifndef PSOCKADDR_IN
      PSOCKADDR_IN equ <PSOCKADDR_IN_IPV6INCOMPATIBLE>
      endif
      ifndef LPSOCKADDR_IN
      LPSOCKADDR_IN equ <LPSOCKADDR_IN_IPV6INCOMPATIBLE>
      endif
      ifndef INADDR_ANY
      INADDR_ANY equ <INADDR_ANY_IPV6INCOMPATIBLE>
      endif
      ifndef INADDR_LOOPBACK
      INADDR_LOOPBACK equ <INADDR_LOOPBACK_IPV6INCOMPATIBLE>
      endif
      ifndef IPPROTO_IP
      IPPROTO_IP equ <IPPROTO_IP_IPV6INCOMPATIBLE>
      endif
      ifndef IP_MULTICAST_IF
      IP_MULTICAST_IF equ <IP_MULTICAST_IF_IPV6INCOMPATIBLE>
      endif
      ifndef IP_MULTICAST_TTL
      IP_MULTICAST_TTL equ <IP_MULTICAST_TTL_IPV6INCOMPATIBLE>
      endif
      ifndef IP_MULTICAST_LOOP
      IP_MULTICAST_LOOP equ <IP_MULTICAST_LOOP_IPV6INCOMPATIBLE>
      endif
      ifndef IP_ADD_MEMBERSHIP
      IP_ADD_MEMBERSHIP equ <IP_ADD_MEMBERSHIP_IPV6INCOMPATIBLE>
      endif
      ifndef IP_DROP_MEMBERSHIP
      IP_DROP_MEMBERSHIP equ <IP_DROP_MEMBERSHIP_IPV6INCOMPATIBLE>
      endif
      ifndef ip_mreq
      ip_mreq equ <ip_mreq_IPV6INCOMPATIBLE>
      endif
      ifndef gethostbyname
      gethostbyname macro a
        exitm <gethostbyname_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef hostent
      hostent equ <hostent_IPV6INCOMPATIBLE>
      endif
      ifndef HOSTENT
      HOSTENT equ <HOSTENT_IPV6INCOMPATIBLE>
      endif
      ifndef PHOSTENT
      PHOSTENT equ <PHOSTENT_IPV6INCOMPATIBLE>
      endif
      ifndef LPHOSTENT
      LPHOSTENT equ <LPHOSTENT_IPV6INCOMPATIBLE>
      endif
      ifndef inet_addr
      inet_addr macro a
        exitm <inet_addr_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef gethostbyaddr
      gethostbyaddr macro a, b, c_
        exitm <gethostbyaddr_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef inet_ntoa
      inet_ntoa macro a
        exitm <inet_ntoa_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef IN_MULTICAST
      IN_MULTICAST macro a
        exitm <IN_MULTICAST_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef IN_CLASSD
      IN_CLASSD macro a
        exitm <IN_CLASSD_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef IP_TTL
      IP_TTL equ <IP_TTL_IPV6INCOMPATIBLE>
      endif
      ifndef IN_CLASSA
      IN_CLASSA macro a
        exitm <IN_CLASSA_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef IN_CLASSB
      IN_CLASSB macro a
        exitm <IN_CLASSB_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef IN_CLASSC
      IN_CLASSC macro a
        exitm <IN_CLASSC_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef INADDR_BROADCAST
      INADDR_BROADCAST macro a
        exitm <INADDR_BROADCAST_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef WSAAsyncGetHostByAddr
      WSAAsyncGetHostByAddr macro a, b, c_, d, e, f, g
        exitm <WSAAsyncGetHostByAddr_IPV6INCOMPATIBLE>
      endm
      endif
      ifndef WSAAsyncGetHostByName
      WSAAsyncGetHostByName macro a, b, c_, d, e
        exitm <WSAAsyncGetHostByName_IPV6INCOMPATIBLE>
      endm
      endif
    endif
  endif
endif
