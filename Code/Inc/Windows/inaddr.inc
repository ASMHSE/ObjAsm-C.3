;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\inaddr.h
;             Created on (UTC) 27/11/2026 12:29:06
;             Last modified on (UTC) 01/09/2021 16:14:04

ifndef H2I_ONCE_inaddr_h
H2I_ONCE_inaddr_h equ 1

ifndef s_addr
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    IN_ADDR struct
      union S_un
        struct S_un_b
          s_b1 UCHAR ?
          s_b2 UCHAR ?
          s_b3 UCHAR ?
          s_b4 UCHAR ?
        ends
        struct S_un_w
          s_w1 USHORT ?
          s_w2 USHORT ?
        ends
        S_addr ULONG ?
      ends
      s_addr equ <S_un.S_addr>
      s_host equ <S_un.S_un_b.s_b2>
      s_net equ <S_un.S_un_b.s_b1>
      s_imp equ <S_un.S_un_w.s_w2>
      s_impno equ <S_un.S_un_b.s_b4>
      s_lh equ <S_un.S_un_b.s_b3>
    IN_ADDR ends
    in_addr typedef IN_ADDR
    PIN_ADDR typedef ptr IN_ADDR
    LPIN_ADDR typedef ptr IN_ADDR
  endif
endif

endif
