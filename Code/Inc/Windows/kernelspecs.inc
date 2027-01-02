;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 14:44:53
;(C) G. Friedrich April 2024
;Source file: d:\objasm\projects\x\h2inc+\header\10.0.22000.0\shared\kernelspecs.h
;             Created on (UTC) 27/11/2026 12:29:07
;             Last modified on (UTC) 21/06/2021 15:58:20

ifndef KERNELSPECS_H
  KERNELSPECS_H equ <>
  include DriverSpecs.inc
  ;[...]
  DISPATCH_LEVEL equ 2
  APC_LEVEL equ 1
  PASSIVE_LEVEL equ 0
  if Defined(_X86_)
    HIGH_LEVEL equ 31
  endif
  if Defined(_AMD64_)
    ifndef HIGH_LEVEL
    HIGH_LEVEL equ 15
    endif
  endif
  ;[...]
  ifndef __drv_setsIRQL
  __drv_setsIRQL macro irql
    exitm <_SAL1_Source_(__drv_setsIRQL,, _Post_ _SA_annotes1(SAL_IRQL, irql))>
  endm
  endif
  ifndef _IRQL_raises_
  _IRQL_raises_ macro irql
    exitm <_SAL2_Source_(_IRQL_raises_,, _Post_ _SA_annotes1(SAL_raiseIRQL, irql))>
  endm
  endif
  ifndef __drv_raisesIRQL
  __drv_raisesIRQL macro irql
    exitm <_SAL1_Source_(__drv_raisesIRQL,, _IRQL_raises_(irql))>
  endm
  endif
  ifndef _IRQL_requires_
  _IRQL_requires_ macro irql
    exitm <_SAL2_Source_(_IRQL_requires_, (irql), _Pre_ _SA_annotes1(SAL_IRQL, irql))>
  endm
  endif
  ifndef __drv_requiresIRQL
  __drv_requiresIRQL macro irql
    exitm <_SAL1_Source_(__drv_requiresIRQL,, _IRQL_requires_(irql))>
  endm
  endif
  ifndef _IRQL_requires_max_
  _IRQL_requires_max_ macro irql
    exitm <_SAL2_Source_(_IRQL_requires_max_, (irql), _Pre_ _SA_annotes1(SAL_maxIRQL, irql))>
  endm
  endif
  ifndef __drv_maxIRQL
  __drv_maxIRQL macro irql
    exitm <_SAL1_Source_(__drv_maxIRQL,, _IRQL_requires_max_(irql))>
  endm
  endif
  ifndef _IRQL_requires_min_
  _IRQL_requires_min_ macro irql
    exitm <_SAL2_Source_(_IRQL_requires_min_, (irql), _Pre_ _SA_annotes1(SAL_minIRQL, irql))>
  endm
  endif
  ifndef __drv_minIRQL
  __drv_minIRQL macro irql
    exitm <_SAL1_Source_(__drv_minIRQL,, _IRQL_requires_min_(irql))>
  endm
  endif
  ifndef _IRQL_saves_
  _IRQL_saves_ equ <_SAL2_Source_(_IRQL_saves_,, _Post_ _SA_annotes0(SAL_saveIRQL))>
  endif
  ifndef __drv_savesIRQL
  __drv_savesIRQL equ <_SAL1_Source_(__drv_savesIRQL,, _IRQL_saves_)>
  endif
  ifndef _IRQL_saves_global_
  _IRQL_saves_global_ macro kind, param
    .err <_IRQL_saves_global_: C code, not translated>
    exitm <0>
  endm
  endif
  ifndef __drv_savesIRQLGlobal
  __drv_savesIRQLGlobal macro kind, param
    exitm <_SAL1_Source_(__drv_savesIRQLGlobal,, _IRQL_saves_global_(kind, param))>
  endm
  endif
  ifndef _IRQL_restores_
  _IRQL_restores_ equ <_SAL2_Source_(_IRQL_restores_,, _Post_ _SA_annotes0(SAL_restoreIRQL))>
  endif
  ifndef __drv_restoresIRQL
  __drv_restoresIRQL equ <_SAL1_Source_(__drv_restoresIRQL,, _IRQL_restores_)>
  endif
  ifndef _IRQL_restores_global_
  _IRQL_restores_global_ macro kind, param
    .err <_IRQL_restores_global_: C code, not translated>
    exitm <0>
  endm
  endif
  ifndef __drv_restoresIRQLGlobal
  __drv_restoresIRQLGlobal macro kind, param
    exitm <_SAL1_Source_(__drv_restoresIRQLGlobal,, _IRQL_restores_global_(kind, param))>
  endm
  endif
  ifndef _IRQL_always_function_min_
  _IRQL_always_function_min_ macro irql
    exitm <_SAL2_Source_(_IRQL_always_function_min_, (irql), _Pre_ _SA_annotes1(SAL_minFunctionIrql, irql))>
  endm
  endif
  ifndef __drv_minFunctionIRQL
  __drv_minFunctionIRQL macro irql
    exitm <_SAL1_Source_(__drv_minFunctionIRQL,, _IRQL_always_function_min_(irql))>
  endm
  endif
  ifndef _IRQL_always_function_max_
  _IRQL_always_function_max_ macro irql
    exitm <_SAL2_Source_(_IRQL_always_function_max_, (irql), _Pre_ _SA_annotes1(SAL_maxFunctionIrql, irql))>
  endm
  endif
  ifndef __drv_maxFunctionIRQL
  __drv_maxFunctionIRQL macro irql
    exitm <_SAL1_Source_(__drv_maxFunctionIRQL,, _IRQL_always_function_max_(irql))>
  endm
  endif
  ifndef _IRQL_requires_same_
  _IRQL_requires_same_ equ <_SAL2_Source_(_IRQL_requires_same_,, _Post_ _SA_annotes0(SAL_sameIRQL))>
  endif
  ifndef __drv_sameIRQL
  __drv_sameIRQL equ <_SAL1_Source_(__drv_sameIRQL,, _IRQL_requires_same_)>
  endif
  ifndef _IRQL_uses_cancel_
  _IRQL_uses_cancel_ equ <_SAL2_Source_(_IRQL_uses_cancel_,, _Post_ _SA_annotes0(SAL_UseCancelIrql))>
  endif
  ifndef __drv_useCancelIRQL
  __drv_useCancelIRQL equ <_SAL1_Source_(__drv_useCancelIRQL,, _IRQL_uses_cancel_)>
  endif
  ifndef _IRQL_inout_
  _IRQL_inout_ equ <_IRQL_saves_ _IRQL_restores_>
  endif
endif
