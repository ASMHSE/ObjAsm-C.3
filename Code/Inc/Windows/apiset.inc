;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\apiset.h
;             Created on (UTC) 27/11/2026 12:29:05
;             Last modified on (UTC) 01/09/2021 16:14:16

ifndef _API_SET_H_
  _API_SET_H_ equ <>
  API_SET_OVERRIDE macro X
    .err <API_SET_OVERRIDE: C code, not translated>
    exitm <0>
  endm
  API_SET_LEGACY_OVERRIDE_DEF macro X
    .err <API_SET_LEGACY_OVERRIDE_DEF: C code, not translated>
    exitm <0>
  endm
  API_SET_OVERRIDE_DEF macro X
    exitm <API_SET_LEGACY_OVERRIDE_DEF(X) PRIVATE>
  endm
  ifdef _M_HYBRID_X86_ARM64
    API_SET_CHPE_GUEST equ <X86>
  else
    ifndef API_SET_CHPE_GUEST
    API_SET_CHPE_GUEST equ <>
    endif
  endif
  ;[...]
  if Defined(_API_SET_LEGACY_TARGET)
    ifndef API_SET
    API_SET macro X
      .err <API_SET: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_DIR
    API_SET_DIR macro X, DIR
      .err <API_SET_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_BY_ORDINAL
    API_SET_BY_ORDINAL macro X, O, PO
      .err <API_SET_BY_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_BY_ORDINAL_DIR
    API_SET_BY_ORDINAL_DIR macro X, O, PO, DIR
      .err <API_SET_BY_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_WITH_OPTIONAL_ORDINAL
    API_SET_WITH_OPTIONAL_ORDINAL macro X, O, PO
      .err <API_SET_WITH_OPTIONAL_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_WITH_OPTIONAL_ORDINAL_DIR
    API_SET_WITH_OPTIONAL_ORDINAL_DIR macro X, O, PO, DIR
      .err <API_SET_WITH_OPTIONAL_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY
    API_SET_LEGACY macro X, L
      .err <API_SET_LEGACY: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_DIR
    API_SET_LEGACY_DIR macro X, L, DIR
      .err <API_SET_LEGACY_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_BY_ORDINAL
    API_SET_LEGACY_BY_ORDINAL macro X, L, O, PO
      .err <API_SET_LEGACY_BY_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_BY_ORDINAL_DIR
    API_SET_LEGACY_BY_ORDINAL_DIR macro X, L, O, PO, DIR
      .err <API_SET_LEGACY_BY_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_WITH_OPTIONAL_ORDINAL
    API_SET_LEGACY_WITH_OPTIONAL_ORDINAL macro X, L, O, PO
      .err <API_SET_LEGACY_WITH_OPTIONAL_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR
    API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR macro X, L, O, PO, DIR
      .err <API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
  elseif Defined(_API_SET_FORWARDER_TARGET)
    ifndef API_SET
    API_SET macro X
      .err <API_SET: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_DIR
    API_SET_DIR macro X, DIR
      .err <API_SET_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_BY_ORDINAL
    API_SET_BY_ORDINAL macro X, O, PO
      .err <API_SET_BY_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_BY_ORDINAL_DIR
    API_SET_BY_ORDINAL_DIR macro X, O, PO, DIR
      .err <API_SET_BY_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_WITH_OPTIONAL_ORDINAL
    API_SET_WITH_OPTIONAL_ORDINAL macro X, O, PO
      .err <API_SET_WITH_OPTIONAL_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_WITH_OPTIONAL_ORDINAL_DIR
    API_SET_WITH_OPTIONAL_ORDINAL_DIR macro X, O, PO, DIR
      .err <API_SET_WITH_OPTIONAL_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY
    API_SET_LEGACY macro X, L
      .err <API_SET_LEGACY: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_DIR
    API_SET_LEGACY_DIR macro X, L, DIR
      .err <API_SET_LEGACY_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_BY_ORDINAL
    API_SET_LEGACY_BY_ORDINAL macro X, L, O, PO
      .err <API_SET_LEGACY_BY_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_BY_ORDINAL_DIR
    API_SET_LEGACY_BY_ORDINAL_DIR macro X, L, O, PO, DIR
      .err <API_SET_LEGACY_BY_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_WITH_OPTIONAL_ORDINAL
    API_SET_LEGACY_WITH_OPTIONAL_ORDINAL macro X, L, O, PO
      .err <API_SET_LEGACY_WITH_OPTIONAL_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR
    API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR macro X, L, O, PO, DIR
      .err <API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
  else
    ifndef API_SET
    API_SET macro X
      exitm <X>
    endm
    endif
    ifndef API_SET_DIR
    API_SET_DIR macro X, DIR
      exitm <X DIR>
    endm
    endif
    ifndef API_SET_BY_ORDINAL
    API_SET_BY_ORDINAL macro X, O, PO
      .err <API_SET_BY_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_BY_ORDINAL_DIR
    API_SET_BY_ORDINAL_DIR macro X, O, PO, DIR
      .err <API_SET_BY_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_WITH_OPTIONAL_ORDINAL
    API_SET_WITH_OPTIONAL_ORDINAL macro X, O, PO
      .err <API_SET_WITH_OPTIONAL_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_WITH_OPTIONAL_ORDINAL_DIR
    API_SET_WITH_OPTIONAL_ORDINAL_DIR macro X, O, PO, DIR
      .err <API_SET_WITH_OPTIONAL_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY
    API_SET_LEGACY macro X, L
      exitm <X>
    endm
    endif
    ifndef API_SET_LEGACY_DIR
    API_SET_LEGACY_DIR macro X, L, DIR
      exitm <X DIR>
    endm
    endif
    ifndef API_SET_LEGACY_BY_ORDINAL
    API_SET_LEGACY_BY_ORDINAL macro X, L, O, PO
      .err <API_SET_LEGACY_BY_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_BY_ORDINAL_DIR
    API_SET_LEGACY_BY_ORDINAL_DIR macro X, L, O, PO, DIR
      .err <API_SET_LEGACY_BY_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_WITH_OPTIONAL_ORDINAL
    API_SET_LEGACY_WITH_OPTIONAL_ORDINAL macro X, L, O, PO
      .err <API_SET_LEGACY_WITH_OPTIONAL_ORDINAL: C code, not translated>
      exitm <0>
    endm
    endif
    ifndef API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR
    API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR macro X, L, O, PO, DIR
      .err <API_SET_LEGACY_WITH_OPTIONAL_ORDINAL_DIR: C code, not translated>
      exitm <0>
    endm
    endif
  endif
  API_SET_LIBRARY macro X
    exitm <LIBRARY X>
  endm
endif
