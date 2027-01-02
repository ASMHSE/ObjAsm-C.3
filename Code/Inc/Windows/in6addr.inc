;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:46:45
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\n22\header\10.0.22000.0\shared\in6addr.h
;             Created on (UTC) 01/09/2021 18:14:04
;             Last modified on (UTC) 01/09/2021 18:14:04

ifndef H2I_ONCE_in6addr_h
H2I_ONCE_in6addr_h equ 1

ifndef s6_addr
  if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
    IN6_ADDR struct @Align
      union u
        Byte_ UCHAR 16 dup (?)
        Word_ USHORT 8 dup (?)
      ends
    IN6_ADDR ends
    in6_addr typedef IN6_ADDR
    PIN6_ADDR typedef ptr IN6_ADDR
    LPIN6_ADDR typedef ptr IN6_ADDR
    in_addr6 equ <in6_addr>
    _S6_un equ <u>
    _S6_u8 equ <Byte_>
    s6_addr equ <_S6_un._S6_u8>
    s6_bytes equ <u.Byte_>
    s6_words equ <u.Word_>
  endif
endif

endif
