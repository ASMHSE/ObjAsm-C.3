;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 15:37:33
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\old\ce\header\10.0.22000.0\shared\specstrings_strict.h
;             Created on (UTC) 21/06/2021 17:58:22
;             Last modified on (UTC) 21/06/2021 17:58:22

ifndef H2I_ONCE_specstrings_strict_h
H2I_ONCE_specstrings_strict_h equ 1

ifndef __SPECSTRINGS_STRICT_LEVEL
  __SPECSTRINGS_STRICT_LEVEL equ 1
endif
if (_MSC_VER ge 1400) and  not Defined(__midl) and  not Defined(_PREFAST_) and (__SPECSTRINGS_STRICT_LEVEL gt 0)
  include specstrings_undef.inc
  ifndef __ecount
  __ecount macro size_
    exitm <_SAL_VERSION_CHECK(__ecount)>
  endm
  endif
  ifndef __bcount
  __bcount macro size_
    exitm <_SAL_VERSION_CHECK(__bcount)>
  endm
  endif
  ifndef __xcount
  __xcount macro size_
    exitm <_SAL_VERSION_CHECK(__xcount)>
  endm
  endif
  ifndef __in
  __in equ <_SAL_VERSION_CHECK(__in)>
  endif
  ifndef __in_ecount
  __in_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__in_ecount)>
  endm
  endif
  ifndef __in_bcount
  __in_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__in_bcount)>
  endm
  endif
  ifndef __in_xcount
  __in_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__in_xcount)>
  endm
  endif
  ifndef __in_z
  __in_z equ <_SAL_VERSION_CHECK(__in_z)>
  endif
  ifndef __in_ecount_z
  __in_ecount_z macro size_
    exitm <_SAL_VERSION_CHECK(__in_ecount_z)>
  endm
  endif
  ifndef __in_bcount_z
  __in_bcount_z macro size_
    exitm <_SAL_VERSION_CHECK(__in_bcount_z)>
  endm
  endif
  ifndef __out
  __out equ <_SAL_VERSION_CHECK(__out)>
  endif
  ifndef __out_ecount
  __out_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__out_ecount)>
  endm
  endif
  ifndef __out_bcount
  __out_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__out_bcount)>
  endm
  endif
  ifndef __out_xcount
  __out_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__out_xcount)>
  endm
  endif
  ifndef __out_ecount_part
  __out_ecount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__out_ecount_part)>
  endm
  endif
  ifndef __out_bcount_part
  __out_bcount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__out_bcount_part)>
  endm
  endif
  ifndef __out_xcount_part
  __out_xcount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__out_xcount_part)>
  endm
  endif
  ifndef __out_ecount_full
  __out_ecount_full macro size_
    exitm <_SAL_VERSION_CHECK(__out_ecount_full)>
  endm
  endif
  ifndef __out_bcount_full
  __out_bcount_full macro size_
    exitm <_SAL_VERSION_CHECK(__out_bcount_full)>
  endm
  endif
  ifndef __out_xcount_full
  __out_xcount_full macro size_
    exitm <_SAL_VERSION_CHECK(__out_xcount_full)>
  endm
  endif
  ifndef __out_z
  __out_z equ <_SAL_VERSION_CHECK(__out_z)>
  endif
  ifndef __out_ecount_z
  __out_ecount_z macro size_
    exitm <_SAL_VERSION_CHECK(__out_ecount_z)>
  endm
  endif
  ifndef __out_bcount_z
  __out_bcount_z macro size_
    exitm <_SAL_VERSION_CHECK(__out_bcount_z)>
  endm
  endif
  ifndef __inout
  __inout equ <_SAL_VERSION_CHECK(__inout)>
  endif
  ifndef __inout_ecount
  __inout_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__inout_ecount)>
  endm
  endif
  ifndef __inout_bcount
  __inout_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__inout_bcount)>
  endm
  endif
  ifndef __inout_xcount
  __inout_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__inout_xcount)>
  endm
  endif
  ifndef __inout_ecount_part
  __inout_ecount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__inout_ecount_part)>
  endm
  endif
  ifndef __inout_bcount_part
  __inout_bcount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__inout_bcount_part)>
  endm
  endif
  ifndef __inout_xcount_part
  __inout_xcount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__inout_xcount_part)>
  endm
  endif
  ifndef __inout_ecount_full
  __inout_ecount_full macro size_
    exitm <_SAL_VERSION_CHECK(__inout_ecount_full)>
  endm
  endif
  ifndef __inout_bcount_full
  __inout_bcount_full macro size_
    exitm <_SAL_VERSION_CHECK(__inout_bcount_full)>
  endm
  endif
  ifndef __inout_xcount_full
  __inout_xcount_full macro size_
    exitm <_SAL_VERSION_CHECK(__inout_xcount_full)>
  endm
  endif
  ifndef __inout_z
  __inout_z equ <__allowed(on_parameter)>
  endif
  ifndef __inout_ecount_z
  __inout_ecount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __inout_bcount_z
  __inout_bcount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __ecount_opt
  __ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __bcount_opt
  __bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __xcount_opt
  __xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __in_opt
  __in_opt equ <_SAL_VERSION_CHECK(__in_opt)>
  endif
  ifndef __in_ecount_opt
  __in_ecount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__in_ecount_opt)>
  endm
  endif
  ifndef __in_bcount_opt
  __in_bcount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__in_bcount_opt)>
  endm
  endif
  ifndef __in_z_opt
  __in_z_opt equ <__allowed(on_parameter)>
  endif
  ifndef __in_ecount_z_opt
  __in_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __in_bcount_z_opt
  __in_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __in_xcount_opt
  __in_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_opt
  __out_opt equ <_SAL_VERSION_CHECK(__out_opt)>
  endif
  ifndef __out_ecount_opt
  __out_ecount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__out_ecount_opt)>
  endm
  endif
  ifndef __out_bcount_opt
  __out_bcount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__out_bcount_opt)>
  endm
  endif
  ifndef __out_xcount_opt
  __out_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_ecount_part_opt
  __out_ecount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_bcount_part_opt
  __out_bcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_xcount_part_opt
  __out_xcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_ecount_full_opt
  __out_ecount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_bcount_full_opt
  __out_bcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_xcount_full_opt
  __out_xcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_ecount_z_opt
  __out_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_bcount_z_opt
  __out_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __inout_opt
  __inout_opt equ <_SAL_VERSION_CHECK(__inout_opt)>
  endif
  ifndef __inout_ecount_opt
  __inout_ecount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__inout_ecount_opt)>
  endm
  endif
  ifndef __inout_bcount_opt
  __inout_bcount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__inout_bcount_opt)>
  endm
  endif
  ifndef __inout_xcount_opt
  __inout_xcount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__inout_xcount_opt)>
  endm
  endif
  ifndef __inout_ecount_part_opt
  __inout_ecount_part_opt macro size_, len
    exitm <_SAL_VERSION_CHECK(__inout_ecount_part_opt)>
  endm
  endif
  ifndef __inout_bcount_part_opt
  __inout_bcount_part_opt macro size_, len
    exitm <_SAL_VERSION_CHECK(__inout_bcount_part_opt)>
  endm
  endif
  ifndef __inout_xcount_part_opt
  __inout_xcount_part_opt macro size_, len
    exitm <_SAL_VERSION_CHECK(__inout_xcount_part_opt)>
  endm
  endif
  ifndef __inout_ecount_full_opt
  __inout_ecount_full_opt macro size_
    exitm <_SAL_VERSION_CHECK(__inout_ecount_full_opt)>
  endm
  endif
  ifndef __inout_bcount_full_opt
  __inout_bcount_full_opt macro size_
    exitm <_SAL_VERSION_CHECK(__inout_bcount_full_opt)>
  endm
  endif
  ifndef __inout_xcount_full_opt
  __inout_xcount_full_opt macro size_
    exitm <_SAL_VERSION_CHECK(__inout_xcount_full_opt)>
  endm
  endif
  ifndef __inout_z_opt
  __inout_z_opt equ <__allowed(on_parameter)>
  endif
  ifndef __inout_ecount_z_opt
  __inout_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __inout_ecount_z_opt
  __inout_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __inout_bcount_z_opt
  __inout_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_ecount
  __deref_ecount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_bcount
  __deref_bcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_xcount
  __deref_xcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_in
  __deref_in equ <_SAL_VERSION_CHECK(__deref_in)>
  endif
  ifndef __deref_in_ecount
  __deref_in_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_in_ecount)>
  endm
  endif
  ifndef __deref_in_bcount
  __deref_in_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_in_bcount)>
  endm
  endif
  ifndef __deref_in_xcount
  __deref_in_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_in_xcount)>
  endm
  endif
  ifndef __deref_out
  __deref_out equ <_SAL_VERSION_CHECK(__deref_out)>
  endif
  ifndef __deref_out_ecount
  __deref_out_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_ecount)>
  endm
  endif
  ifndef __deref_out_bcount
  __deref_out_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_bcount)>
  endm
  endif
  ifndef __deref_out_xcount
  __deref_out_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_xcount)>
  endm
  endif
  ifndef __deref_out_ecount_part
  __deref_out_ecount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__deref_out_ecount_part)>
  endm
  endif
  ifndef __deref_out_bcount_part
  __deref_out_bcount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__deref_out_bcount_part)>
  endm
  endif
  ifndef __deref_out_xcount_part
  __deref_out_xcount_part macro size_, len
    exitm <_SAL_VERSION_CHECK(__deref_out_xcount_part)>
  endm
  endif
  ifndef __deref_out_ecount_full
  __deref_out_ecount_full macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_ecount_full)>
  endm
  endif
  ifndef __deref_out_bcount_full
  __deref_out_bcount_full macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_bcount_full)>
  endm
  endif
  ifndef __deref_out_xcount_full
  __deref_out_xcount_full macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_xcount_full)>
  endm
  endif
  ifndef __deref_out_z
  __deref_out_z equ <__allowed(on_parameter)>
  endif
  ifndef __deref_out_ecount_z
  __deref_out_ecount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_out_bcount_z
  __deref_out_bcount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout
  __deref_inout equ <_SAL_VERSION_CHECK(__deref_inout)>
  endif
  ifndef __deref_inout_ecount
  __deref_inout_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_inout_ecount)>
  endm
  endif
  ifndef __deref_inout_bcount
  __deref_inout_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_inout_bcount)>
  endm
  endif
  ifndef __deref_inout_xcount
  __deref_inout_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_inout_xcount)>
  endm
  endif
  ifndef __deref_inout_ecount_part
  __deref_inout_ecount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_part
  __deref_inout_bcount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_xcount_part
  __deref_inout_xcount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_ecount_full
  __deref_inout_ecount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_full
  __deref_inout_bcount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_xcount_full
  __deref_inout_xcount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_z
  __deref_inout_z equ <__allowed(on_parameter)>
  endif
  ifndef __deref_inout_ecount_z
  __deref_inout_ecount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_z
  __deref_inout_bcount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_ecount_opt
  __deref_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_bcount_opt
  __deref_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_xcount_opt
  __deref_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_in_opt
  __deref_in_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_in_opt_out
  __deref_in_opt_out equ <__allowed(on_parameter)>
  endif
  ifndef __deref_in_ecount_opt
  __deref_in_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_in_bcount_opt
  __deref_in_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_in_xcount_opt
  __deref_in_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_out_opt
  __deref_out_opt equ <_SAL_VERSION_CHECK(__deref_out_opt)>
  endif
  ifndef __deref_out_ecount_opt
  __deref_out_ecount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_ecount_opt)>
  endm
  endif
  ifndef __deref_out_bcount_opt
  __deref_out_bcount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_bcount_opt)>
  endm
  endif
  ifndef __deref_out_xcount_opt
  __deref_out_xcount_opt macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_xcount_opt)>
  endm
  endif
  ifndef __deref_out_ecount_part_opt
  __deref_out_ecount_part_opt macro size_, len
    exitm <_SAL_VERSION_CHECK(__deref_out_ecount_part_opt)>
  endm
  endif
  ifndef __deref_out_bcount_part_opt
  __deref_out_bcount_part_opt macro size_, len
    exitm <_SAL_VERSION_CHECK(__deref_out_bcount_part_opt)>
  endm
  endif
  ifndef __deref_out_xcount_part_opt
  __deref_out_xcount_part_opt macro size_, len
    exitm <_SAL_VERSION_CHECK(__deref_out_xcount_part_opt)>
  endm
  endif
  ifndef __deref_out_ecount_full_opt
  __deref_out_ecount_full_opt macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_ecount_full_opt)>
  endm
  endif
  ifndef __deref_out_bcount_full_opt
  __deref_out_bcount_full_opt macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_bcount_full_opt)>
  endm
  endif
  ifndef __deref_out_xcount_full_opt
  __deref_out_xcount_full_opt macro size_
    exitm <_SAL_VERSION_CHECK(__deref_out_xcount_full_opt)>
  endm
  endif
  ifndef __deref_out_z_opt
  __deref_out_z_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_out_ecount_z_opt
  __deref_out_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_out_bcount_z_opt
  __deref_out_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_opt
  __deref_inout_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_inout_ecount_opt
  __deref_inout_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_opt
  __deref_inout_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_xcount_opt
  __deref_inout_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_ecount_part_opt
  __deref_inout_ecount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_part_opt
  __deref_inout_bcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_xcount_part_opt
  __deref_inout_xcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_ecount_full_opt
  __deref_inout_ecount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_full_opt
  __deref_inout_bcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_xcount_full_opt
  __deref_inout_xcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_z_opt
  __deref_inout_z_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_inout_ecount_z_opt
  __deref_inout_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_bcount_z_opt
  __deref_inout_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_ecount
  __deref_opt_ecount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_bcount
  __deref_opt_bcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_xcount
  __deref_opt_xcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_in
  __deref_opt_in equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_in_ecount
  __deref_opt_in_ecount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_in_bcount
  __deref_opt_in_bcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_in_xcount
  __deref_opt_in_xcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out
  __deref_opt_out equ <_SAL_VERSION_CHECK(__deref_opt_out)>
  endif
  ifndef __deref_opt_out_ecount
  __deref_opt_out_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_opt_out_ecount)>
  endm
  endif
  ifndef __deref_opt_out_bcount
  __deref_opt_out_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_opt_out_bcount)>
  endm
  endif
  ifndef __deref_opt_out_xcount
  __deref_opt_out_xcount macro size_
    exitm <_SAL_VERSION_CHECK(__deref_opt_out_xcount)>
  endm
  endif
  ifndef __deref_opt_out_ecount_part
  __deref_opt_out_ecount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_bcount_part
  __deref_opt_out_bcount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_xcount_part
  __deref_opt_out_xcount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_ecount_full
  __deref_opt_out_ecount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_bcount_full
  __deref_opt_out_bcount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_xcount_full
  __deref_opt_out_xcount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout
  __deref_opt_inout equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_inout_ecount
  __deref_opt_inout_ecount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount
  __deref_opt_inout_bcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_xcount
  __deref_opt_inout_xcount macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_ecount_part
  __deref_opt_inout_ecount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_part
  __deref_opt_inout_bcount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_xcount_part
  __deref_opt_inout_xcount_part macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_ecount_full
  __deref_opt_inout_ecount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_full
  __deref_opt_inout_bcount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_xcount_full
  __deref_opt_inout_xcount_full macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_z
  __deref_opt_inout_z equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_inout_ecount_z
  __deref_opt_inout_ecount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_z
  __deref_opt_inout_bcount_z macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_ecount_opt
  __deref_opt_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_bcount_opt
  __deref_opt_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_xcount_opt
  __deref_opt_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_in_opt
  __deref_opt_in_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_in_ecount_opt
  __deref_opt_in_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_in_bcount_opt
  __deref_opt_in_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_in_xcount_opt
  __deref_opt_in_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_opt
  __deref_opt_out_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_out_ecount_opt
  __deref_opt_out_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_bcount_opt
  __deref_opt_out_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_xcount_opt
  __deref_opt_out_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_ecount_part_opt
  __deref_opt_out_ecount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_bcount_part_opt
  __deref_opt_out_bcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_xcount_part_opt
  __deref_opt_out_xcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_ecount_full_opt
  __deref_opt_out_ecount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_bcount_full_opt
  __deref_opt_out_bcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_xcount_full_opt
  __deref_opt_out_xcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_z_opt
  __deref_opt_out_z_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_out_ecount_z_opt
  __deref_opt_out_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_out_bcount_z_opt
  __deref_opt_out_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_opt
  __deref_opt_inout_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_inout_ecount_opt
  __deref_opt_inout_ecount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_opt
  __deref_opt_inout_bcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_xcount_opt
  __deref_opt_inout_xcount_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_ecount_part_opt
  __deref_opt_inout_ecount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_part_opt
  __deref_opt_inout_bcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_xcount_part_opt
  __deref_opt_inout_xcount_part_opt macro size_, len
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_ecount_full_opt
  __deref_opt_inout_ecount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_full_opt
  __deref_opt_inout_bcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_xcount_full_opt
  __deref_opt_inout_xcount_full_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_z_opt
  __deref_opt_inout_z_opt equ <__allowed(on_parameter)>
  endif
  ifndef __deref_opt_inout_ecount_z_opt
  __deref_opt_inout_ecount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_opt_inout_bcount_z_opt
  __deref_opt_inout_bcount_z_opt macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_in_ecount_iterator
  __deref_in_ecount_iterator macro size_, incr
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_out_ecount_iterator
  __deref_out_ecount_iterator macro size_, incr
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_inout_ecount_iterator
  __deref_inout_ecount_iterator macro size_, incr
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_realloc_bcount
  __deref_realloc_bcount macro insize, outsize
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_
  _Outptr_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_result_maybenull_
  _Outptr_result_maybenull_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_opt_
  _Outptr_opt_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_opt_result_maybenull_
  _Outptr_opt_result_maybenull_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_result_z_
  _Outptr_result_z_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_opt_result_z_
  _Outptr_opt_result_z_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_result_maybenull_z_
  _Outptr_result_maybenull_z_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_opt_result_maybenull_z_
  _Outptr_opt_result_maybenull_z_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_result_nullonfailure_
  _Outptr_result_nullonfailure_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_opt_result_nullonfailure_
  _Outptr_opt_result_nullonfailure_ equ <__allowed(on_parameter)>
  endif
  ifndef _COM_Outptr_
  _COM_Outptr_ equ <__allowed(on_parameter)>
  endif
  ifndef _COM_Outptr_result_maybenull_
  _COM_Outptr_result_maybenull_ equ <__allowed(on_parameter)>
  endif
  ifndef _COM_Outptr_opt_
  _COM_Outptr_opt_ equ <__allowed(on_parameter)>
  endif
  ifndef _COM_Outptr_opt_result_maybenull_
  _COM_Outptr_opt_result_maybenull_ equ <__allowed(on_parameter)>
  endif
  ifndef _Outptr_result_buffer_
  _Outptr_result_buffer_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_buffer_
  _Outptr_opt_result_buffer_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_buffer_to_
  _Outptr_result_buffer_to_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_buffer_to_
  _Outptr_opt_result_buffer_to_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_buffer_all_
  _Outptr_result_buffer_all_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_buffer_all_
  _Outptr_opt_result_buffer_all_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_buffer_maybenull_
  _Outptr_result_buffer_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_buffer_maybenull_
  _Outptr_opt_result_buffer_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_buffer_to_maybenull_
  _Outptr_result_buffer_to_maybenull_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_buffer_to_maybenull_
  _Outptr_opt_result_buffer_to_maybenull_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_buffer_all_maybenull_
  _Outptr_result_buffer_all_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_buffer_all_maybenull_
  _Outptr_opt_result_buffer_all_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_bytebuffer_
  _Outptr_result_bytebuffer_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_bytebuffer_
  _Outptr_opt_result_bytebuffer_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_bytebuffer_to_
  _Outptr_result_bytebuffer_to_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_bytebuffer_to_
  _Outptr_opt_result_bytebuffer_to_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_bytebuffer_all_
  _Outptr_result_bytebuffer_all_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_bytebuffer_all_
  _Outptr_opt_result_bytebuffer_all_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_bytebuffer_maybenull_
  _Outptr_result_bytebuffer_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_bytebuffer_maybenull_
  _Outptr_opt_result_bytebuffer_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_bytebuffer_to_maybenull_
  _Outptr_result_bytebuffer_to_maybenull_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_bytebuffer_to_maybenull_
  _Outptr_opt_result_bytebuffer_to_maybenull_ macro size_, count
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_result_bytebuffer_all_maybenull_
  _Outptr_result_bytebuffer_all_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Outptr_opt_result_bytebuffer_all_maybenull_
  _Outptr_opt_result_bytebuffer_all_maybenull_ macro size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef _Deref_out_
  _Deref_out_ equ <_SAL_VERSION_CHECK(_Deref_out_)>
  endif
  ifndef _Deref_out_opt_
  _Deref_out_opt_ equ <_SAL_VERSION_CHECK(_Deref_out_opt_)>
  endif
  ifndef _Deref_opt_out_
  _Deref_opt_out_ equ <_SAL_VERSION_CHECK(_Deref_opt_out_)>
  endif
  ifndef _Deref_opt_out_opt_
  _Deref_opt_out_opt_ equ <_SAL_VERSION_CHECK(_Deref_opt_out_opt_)>
  endif
  ifndef _In_count_
  _In_count_ macro size_
    exitm <_SAL_VERSION_CHECK(_In_count_)>
  endm
  endif
  ifndef _In_opt_count_
  _In_opt_count_ macro size_
    exitm <_SAL_VERSION_CHECK(_In_opt_count_)>
  endm
  endif
  ifndef _In_bytecount_
  _In_bytecount_ macro size_
    exitm <_SAL_VERSION_CHECK(_In_bytecount_)>
  endm
  endif
  ifndef _In_opt_bytecount_
  _In_opt_bytecount_ macro size_
    exitm <_SAL_VERSION_CHECK(_In_opt_bytecount_)>
  endm
  endif
  ifndef _Out_cap_
  _Out_cap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Out_cap_)>
  endm
  endif
  ifndef _Out_opt_cap_
  _Out_opt_cap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Out_opt_cap_)>
  endm
  endif
  ifndef _Out_bytecap_
  _Out_bytecap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Out_bytecap_)>
  endm
  endif
  ifndef _Out_opt_bytecap_
  _Out_opt_bytecap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Out_opt_bytecap_)>
  endm
  endif
  ifndef _Deref_post_count_
  _Deref_post_count_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_count_)>
  endm
  endif
  ifndef _Deref_post_opt_count_
  _Deref_post_opt_count_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_opt_count_)>
  endm
  endif
  ifndef _Deref_post_bytecount_
  _Deref_post_bytecount_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_bytecount_)>
  endm
  endif
  ifndef _Deref_post_opt_bytecount_
  _Deref_post_opt_bytecount_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_opt_bytecount_)>
  endm
  endif
  ifndef _Deref_post_cap_
  _Deref_post_cap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_cap_)>
  endm
  endif
  ifndef _Deref_post_opt_cap_
  _Deref_post_opt_cap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_opt_cap_)>
  endm
  endif
  ifndef _Deref_post_bytecap_
  _Deref_post_bytecap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_bytecap_)>
  endm
  endif
  ifndef _Deref_post_opt_bytecap_
  _Deref_post_opt_bytecap_ macro size_
    exitm <_SAL_VERSION_CHECK(_Deref_post_opt_bytecap_)>
  endm
  endif
  ifndef _At_
  _At_ macro expr, annotes
    exitm <__allowed(on_parameter_or_return)>
  endm
  endif
  ifndef _When_
  _When_ macro expr, annotes
    exitm <__allowed(on_parameter_or_return)>
  endm
  endif
  ifndef __success
  __success macro expr
    exitm <_SAL_VERSION_CHECK(__success)>
  endm
  endif
  ifndef __out_awcount
  __out_awcount macro expr, size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __in_awcount
  __in_awcount macro expr, size_
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __nullterminated
  __nullterminated equ <_SAL_VERSION_CHECK(__nullterminated)>
  endif
  ifndef __nullnullterminated
  __nullnullterminated equ <_SAL_VERSION_CHECK(__nullnullterminated)>
  endif
  ifndef __reserved
  __reserved equ <_SAL_VERSION_CHECK(__reserved)>
  endif
  ifndef __checkReturn
  __checkReturn equ <_SAL_VERSION_CHECK(__checkReturn)>
  endif
  ifndef __typefix
  __typefix macro ctype
    exitm <__allowed(on_parameter_or_return)>
  endm
  endif
  ifndef __override
  __override equ <__allowed(on_function)>
  endif
  ifndef __callback
  __callback equ <__allowed(on_function)>
  endif
  ifndef __format_string
  __format_string equ <__allowed(on_parameter_or_return)>
  endif
  ifndef __blocksOn
  __blocksOn macro resource
    exitm <__allowed(on_function)>
  endm
  endif
  ifndef __fallthrough
  __fallthrough equ <__allowed(as_statement)>
  endif
  ifndef __range
  __range macro lb, ub
    exitm <__allowed(on_return)>
  endm
  endif
  ifndef __in_range
  __in_range macro lb, ub
    exitm <_SAL_VERSION_CHECK(__in_range)>
  endm
  endif
  ifndef __out_range
  __out_range macro lb, ub
    exitm <_SAL_VERSION_CHECK(__out_range)>
  endm
  endif
  ifndef __deref_in_range
  __deref_in_range macro lb, ub
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deref_out_range
  __deref_out_range macro lb, ub
    exitm <_SAL_VERSION_CHECK(__deref_out_range)>
  endm
  endif
  ifndef __deref_inout_range
  __deref_inout_range macro lb, ub
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __field_range
  __field_range macro lb, ub
    exitm <_SAL_VERSION_CHECK(__field_range)>
  endm
  endif
  ifndef __range_max
  __range_max macro a, b
    exitm <__allowed(on_return)>
  endm
  endif
  ifndef __range_min
  __range_min macro a, b
    exitm <__allowed(on_return)>
  endm
  endif
  ifndef __bound
  __bound equ <__allowed(on_return)>
  endif
  ifndef __in_bound
  __in_bound equ <__allowed(on_parameter)>
  endif
  ifndef __out_bound
  __out_bound equ <__allowed(on_parameter)>
  endif
  ifndef __deref_out_bound
  __deref_out_bound equ <__allowed(on_parameter)>
  endif
  ifndef __assume_bound
  __assume_bound macro i
    exitm <__allowed(as_statement_with_arg (i))>
  endm
  endif
  ifndef __analysis_assume_nullterminated
  __analysis_assume_nullterminated macro x
    exitm <__allowed(as_statement_with_arg (x))>
  endm
  endif
  ifndef __allocator
  __allocator equ <__allowed(on_function)>
  endif
  ifndef __deallocate
  __deallocate macro kind
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __deallocate_opt
  __deallocate_opt macro kind
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __post_invalid
  __post_invalid equ <__allowed(on_parameter_or_return)>
  endif
  ifndef __post_nullnullterminated
  __post_nullnullterminated equ <__allowed(on_parameter_or_return)>
  endif
  ifndef __null
  __null equ <__allowed(on_typedecl)>
  endif
  ifndef __notnull
  __notnull equ <__allowed(on_typedecl)>
  endif
  ifndef __maybenull
  __maybenull equ <__allowed(on_typedecl)>
  endif
  ifndef __exceptthat
  __exceptthat equ <__allowed(on_typedecl)>
  endif
  ifndef __field_ecount
  __field_ecount macro size_
    exitm <_SAL_VERSION_CHECK(__field_ecount)>
  endm
  endif
  ifndef __field_bcount
  __field_bcount macro size_
    exitm <_SAL_VERSION_CHECK(__field_bcount)>
  endm
  endif
  ifndef __field_xcount
  __field_xcount macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_ecount_opt
  __field_ecount_opt macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_bcount_opt
  __field_bcount_opt macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_xcount_opt
  __field_xcount_opt macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_ecount_part
  __field_ecount_part macro size_, init
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_bcount_part
  __field_bcount_part macro size_, init
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_xcount_part
  __field_xcount_part macro size_, init
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_ecount_part_opt
  __field_ecount_part_opt macro size_, init
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_bcount_part_opt
  __field_bcount_part_opt macro size_, init
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_xcount_part_opt
  __field_xcount_part_opt macro size_, init
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_ecount_full
  __field_ecount_full macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_bcount_full
  __field_bcount_full macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_xcount_full
  __field_xcount_full macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_ecount_full_opt
  __field_ecount_full_opt macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_bcount_full_opt
  __field_bcount_full_opt macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_xcount_full_opt
  __field_xcount_full_opt macro size_
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __field_nullterminated
  __field_nullterminated equ <__allowed(on_field)>
  endif
  ifndef __struct_bcount
  __struct_bcount macro size_
    exitm <__allowed(on_struct)>
  endm
  endif
  ifndef __struct_xcount
  __struct_xcount macro size_
    exitm <__allowed(on_struct)>
  endm
  endif
  ifndef __control_entrypoint
  __control_entrypoint macro category
    exitm <__allowed(on_function)>
  endm
  endif
  ifndef __rpc_entry
  __rpc_entry equ <__allowed(on_function)>
  endif
  ifndef __kernel_entry
  __kernel_entry equ <__allowed(on_function)>
  endif
  ifndef __gdi_entry
  __gdi_entry equ <__allowed(on_function)>
  endif
  ifndef __in_data_source
  __in_data_source macro src_sym
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_data_source
  __out_data_source macro src_sym
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __field_data_source
  __field_data_source macro src_sym
    exitm <__allowed(on_field)>
  endm
  endif
  ifndef __this_out_data_source
  __this_out_data_source macro src_syn
    exitm <__allowed(on_function)>
  endm
  endif
  ifndef __out_validated
  __out_validated macro filetype_sym
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __this_out_validated
  __this_out_validated macro filetype_sym
    exitm <__allowed(on_function)>
  endm
  endif
  ifndef __file_parser
  __file_parser macro filetype_sym
    exitm <__allowed(on_function)>
  endm
  endif
  ifndef __file_parser_class
  __file_parser_class macro filetype_sym
    exitm <__allowed(on_struct)>
  endm
  endif
  ifndef __file_parser_library
  __file_parser_library macro filetype_sym
    exitm <__allowed(as_global_decl)>
  endm
  endif
  ifndef __source_code_content
  __source_code_content macro codetype_sym
    exitm <__allowed(as_global_decl)>
  endm
  endif
  ifndef __class_code_content
  __class_code_content macro codetype_sym
    exitm <__allowed(on_struct)>
  endm
  endif
  ifndef __encoded_pointer
  __encoded_pointer equ <>
  endif
  ifndef __encoded_array
  __encoded_array equ <>
  endif
  ifndef __field_encoded_pointer
  __field_encoded_pointer equ <__allowed(on_field)>
  endif
  ifndef __field_encoded_array
  __field_encoded_array equ <__allowed(on_field)>
  endif
  ifndef __transfer
  __transfer macro formal
    exitm <__allowed(on_parameter_or_return)>
  endm
  endif
  ifndef __assume_validated
  __assume_validated macro exp
    exitm <__allowed(as_statement_with_arg (exp))>
  endm
  endif
  ifndef __analysis_assume
  __analysis_assume macro expr
    exitm <__allowed(as_statement_with_arg (expr))>
  endm
  endif
  ifndef __analysis_assert
  __analysis_assert macro expr
    exitm <__allowed(as_statement_with_arg (expr))>
  endm
  endif
  ifndef __analysis_hint
  __analysis_hint macro hint
    exitm <__allowed(on_function)>
  endm
  endif
  ifndef __type_has_adt_prop
  __type_has_adt_prop macro adt, prop
    exitm <__allowed(on_typdecl)>
  endm
  endif
  ifndef __out_has_adt_prop
  __out_has_adt_prop macro adt, prop
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_not_has_adt_prop
  __out_not_has_adt_prop macro adt, prop
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_transfer_adt_prop
  __out_transfer_adt_prop macro arg
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __out_has_type_adt_props
  __out_has_type_adt_props macro typ
    exitm <__allowed(on_parameter)>
  endm
  endif
  ifndef __possibly_notnullterminated
  __possibly_notnullterminated equ <__allowed(on_parameter_or_return)>
  endif
  ifndef __volatile
  __volatile equ <__allowed(on_global_or_field)>
  endif
  ifndef __deref_volatile
  __deref_volatile equ <__allowed(on_global_or_field)>
  endif
  ifndef __nonvolatile
  __nonvolatile equ <__allowed(on_global_or_field)>
  endif
  ifndef __deref_nonvolatile
  __deref_nonvolatile equ <__allowed(on_global_or_field)>
  endif
  if (__SPECSTRINGS_STRICT_LEVEL gt 1)
  endif
  ifndef __in_nz
  __in_nz equ <>
  endif
  ifndef __in_ecount_nz
  __in_ecount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __in_bcount_nz
  __in_bcount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __out_nz
  __out_nz equ <>
  endif
  ifndef __out_nz_opt
  __out_nz_opt equ <>
  endif
  ifndef __out_ecount_nz
  __out_ecount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __out_bcount_nz
  __out_bcount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __inout_nz
  __inout_nz equ <>
  endif
  ifndef __inout_ecount_nz
  __inout_ecount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __inout_bcount_nz
  __inout_bcount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __in_nz_opt
  __in_nz_opt equ <>
  endif
  ifndef __in_ecount_nz_opt
  __in_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __in_bcount_nz_opt
  __in_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __out_ecount_nz_opt
  __out_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __out_bcount_nz_opt
  __out_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __inout_nz_opt
  __inout_nz_opt equ <>
  endif
  ifndef __inout_ecount_nz_opt
  __inout_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __inout_bcount_nz_opt
  __inout_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_out_nz
  __deref_out_nz equ <>
  endif
  ifndef __deref_out_ecount_nz
  __deref_out_ecount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __deref_out_bcount_nz
  __deref_out_bcount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __deref_inout_nz
  __deref_inout_nz equ <>
  endif
  ifndef __deref_inout_ecount_nz
  __deref_inout_ecount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __deref_inout_bcount_nz
  __deref_inout_bcount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __deref_out_nz_opt
  __deref_out_nz_opt equ <>
  endif
  ifndef __deref_out_ecount_nz_opt
  __deref_out_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_out_bcount_nz_opt
  __deref_out_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_inout_nz_opt
  __deref_inout_nz_opt equ <>
  endif
  ifndef __deref_inout_ecount_nz_opt
  __deref_inout_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_inout_bcount_nz_opt
  __deref_inout_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_opt_inout_nz
  __deref_opt_inout_nz equ <>
  endif
  ifndef __deref_opt_inout_ecount_nz
  __deref_opt_inout_ecount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __deref_opt_inout_bcount_nz
  __deref_opt_inout_bcount_nz macro size_
    exitm <>
  endm
  endif
  ifndef __deref_opt_out_nz_opt
  __deref_opt_out_nz_opt equ <>
  endif
  ifndef __deref_opt_out_ecount_nz_opt
  __deref_opt_out_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_opt_out_bcount_nz_opt
  __deref_opt_out_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_opt_inout_nz_opt
  __deref_opt_inout_nz_opt equ <>
  endif
  ifndef __deref_opt_inout_ecount_nz_opt
  __deref_opt_inout_ecount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref_opt_inout_bcount_nz_opt
  __deref_opt_inout_bcount_nz_opt macro size_
    exitm <>
  endm
  endif
  ifndef __deref
  __deref equ <>
  endif
  ifndef __pre
  __pre equ <>
  endif
  ifndef __post
  __post equ <>
  endif
  ifndef __readableTo
  __readableTo macro count
    exitm <>
  endm
  endif
  ifndef __writableTo
  __writableTo macro count
    exitm <>
  endm
  endif
  ifndef __maybevalid
  __maybevalid equ <>
  endif
  ifndef __inexpressible_readableTo
  __inexpressible_readableTo macro string
    exitm <>
  endm
  endif
  ifndef __data_entrypoint
  __data_entrypoint macro category
    exitm <>
  endm
  endif
  ifndef __readonly
  __readonly equ <>
  endif
  ifndef __byte_writableTo
  __byte_writableTo macro count
    exitm <>
  endm
  endif
  ifndef __byte_readableTo
  __byte_readableTo macro count
    exitm <>
  endm
  endif
  ifndef __elem_readableTo
  __elem_readableTo macro count
    exitm <>
  endm
  endif
  ifndef __elem_writableTo
  __elem_writableTo macro count
    exitm <>
  endm
  endif
  ifndef __valid
  __valid equ <>
  endif
  ifndef __notvalid
  __notvalid equ <>
  endif
  ifndef __refparam
  __refparam equ <>
  endif
  ifndef __precond
  __precond macro condition
    exitm <>
  endm
  endif
  if  not Defined(_MSC_EXTENSIONS) and  not Defined(_PREFAST_) and  not Defined(OACR)
    __allowed macro p
      exitm <>
    endm
  else
    __allowed macro p
      .err <__allowed: C code, not translated>
      exitm <0>
    endm
    __$allowed_as_global_decl equ <>
    __$allowed_as_statement_with_arg macro x
      .err <__$allowed_as_statement_with_arg: C code, not translated>
      exitm <0>
    endm
    __$allowed_as_statement equ __$allowed_as_statement_with_arg(1)
    __$allowed_on_function_or_typedecl equ <>
    if (__SPECSTRINGS_STRICT_LEVEL eq 1) or (__SPECSTRINGS_STRICT_LEVEL eq 2)
      __$allowed_on_typedecl equ <>
      __$allowed_on_return equ <>
      __$allowed_on_parameter equ <>
      __$allowed_on_function equ <>
      __$allowed_on_struct equ <>
      __$allowed_on_field equ <>
      __$allowed_on_parameter_or_return equ <>
      __$allowed_on_global_or_field equ <>
    elseif __SPECSTRINGS_STRICT_LEVEL eq 3
      ifndef __$allowed_on_typedecl
      __$allowed_on_typedecl equ <>
      endif
      ifndef __$allowed_on_return
      __$allowed_on_return equ <[ returnvalue : OnReturnOnly ]>
      endif
      ifndef __$allowed_on_parameter
      __$allowed_on_parameter equ <[ OnParameterOnly ]>
      endif
      ifndef __$allowed_on_function
      __$allowed_on_function equ <[ method : OnFunctionOnly ]>
      endif
      ifndef __$allowed_on_struct
      __$allowed_on_struct equ <[ OnStructOnly ]>
      endif
      ifndef __$allowed_on_field
      __$allowed_on_field equ <[ OnFieldOnly ]>
      endif
      ifndef __$allowed_on_parameter_or_return
      __$allowed_on_parameter_or_return equ <[ OnParameterOrReturnOnly ]>
      endif
      ifndef __$allowed_on_global_or_field
      __$allowed_on_global_or_field equ <>
      endif
      ;[...]
      SA macro x
        .err <SA: C code, not translated>
        exitm <0>
      endm
      DECL_SA macro name_, loc
        .err <DECL_SA: C code, not translated>
        exitm <0>
      endm
      DECL_SA(OnParameterOnly, SA(Parameter))
      DECL_SA(OnReturnOnly, SA(ReturnValue))
      DECL_SA(OnFunctionOnly, SA(Method))
      DECL_SA(OnStructOnly, SA(Struct))
      DECL_SA(OnFieldOnly, SA(Field))
      DECL_SA(OnParameterOrReturnOnly, SA(Parameter) or SA(ReturnValue))
    endif
  endif
endif

endif
