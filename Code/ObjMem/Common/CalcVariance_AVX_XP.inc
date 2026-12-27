; ==================================================================================================
; Title:      CalcVariance_AVX_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Before including this file, define ProcName and SRC_TYPE.
;               - Page safe: only values that belong to the array are read.
; ==================================================================================================


ifndef StatPath
  StatPath catstr ObjMemPath, <Common\>
endif
% include &StatPath&Stat_AVX_XP.inc

;Register usage: 0 = D, 1 = D2, 2 = c (QWORD: high halves), 3 = temporary (QWORD: low halves of c),
;                4, 5 = temporary

if TARGET_BITNESS eq 32
  $pSrc  textequ <ecx>
  $Count textequ <edx>
else
  $pSrc  textequ <rax>                                  ;rcx, rdx and r8 are preserved for the _SCL
  $Count textequ <r9>                                   ;  procedure
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceDW_AVX / CalcVarianceQW_AVX / CalcVarianceR4_AVX / CalcVarianceR8_AVX
; Purpose:    Calculate the population variance of an array.
; Arguments:  Arg1: -> Array of SDWORDs, SQWORDs, REAL4s or REAL8s.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.
; Links:      https://en.wikipedia.org/wiki/Algorithms_for_calculating_variance
; Notes:      If a FP exception occurs (invalid operation, denormal operand, zero divide, overflow),
;             the result is NaN.
;             If one of these exceptions or an underflow occurs, the work is left to the _SCL
;             procedure, whose exponent range is larger. So all variants return the same.
;             MXCSR is preserved, except for the precision flag.
; Formulas:   Var = (D2*N-D^2)/N^2
;             where D: Sum(y-c), D2: Sum((y-c)^2), c: reference value, N: Array size.
;             c is the median of the first, the middle and the last value. Subtracting it doesn't
;             change the variance, but avoids that the significant digits get lost if the values
;             are large compared to their deviation.

$$ScalarProc catstr <CalcVariance>, $$TypeName, <_SCL>

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pArray:POINTER, xCount:XWORD, pVariance:POINTER
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> Array
  mov edx, [esp + 8]                                    ;edx = xCount
else
  mov r9, rdx                                           ;r9 = xCount
endif
  test $Count, $Count
  jz @@Scalar                                           ;Don't read the first value
  $$MxCsrEnter
if TARGET_BITNESS eq 64
  mov rax, rcx                                          ;rax -> Array
endif
if TARGET_BITNESS eq 32
  $$LoadC ecx, edx, [esp + 8 + 8], 3
else
  $$LoadC rax, r9, rdx, 3
endif
  vxorpd xmm0, xmm0, xmm0
  vxorpd xmm1, xmm1, xmm1
if SRC_IS_QWORD
  sub $Count, 4
  jb @@Tail

align ALIGN_CODE
@@Loop:
  $$Diff ymm, 4, 5, 3, $pSrc
  vaddpd ymm0, ymm0, ymm4
  vmulpd ymm4, ymm4, ymm4
  vaddpd ymm1, ymm1, ymm4
  add $pSrc, 4*sizeof(SRC_TYPE)
  sub $Count, 4
  jae @@Loop
else
  sub $Count, 8
  jb @@Tail

align ALIGN_CODE
@@Loop:
  $$Diff ymm, 4, 3, 3, $pSrc
  $$Diff ymm, 5, 3, 3, $pSrc + 4*sizeof(SRC_TYPE)
  vaddpd ymm3, ymm4, ymm5
  vmulpd ymm4, ymm4, ymm4
  vmulpd ymm5, ymm5, ymm5
  vaddpd ymm0, ymm0, ymm3
  vaddpd ymm4, ymm4, ymm5
  add $pSrc, 8*sizeof(SRC_TYPE)
  vaddpd ymm1, ymm1, ymm4
  sub $Count, 8
  jae @@Loop
endif

@@Tail:                                                 ;The lower bits of the count are still valid
if SRC_IS_QWORD eq 0
  test $Count, 4
  jz @F
  $$Diff ymm, 4, 3, 3, $pSrc
  vaddpd ymm0, ymm0, ymm4
  vmulpd ymm4, ymm4, ymm4
  vaddpd ymm1, ymm1, ymm4
  add $pSrc, 4*sizeof(SRC_TYPE)
@@:
endif
  $$Reduce4 0, 4
  $$Reduce4 1, 4
  test $Count, 2
  jz @F
  $$Diff xmm, 4, 5, 3, $pSrc
  vaddpd xmm0, xmm0, xmm4
  vmulpd xmm4, xmm4, xmm4
  vaddpd xmm1, xmm1, xmm4
  add $pSrc, 2*sizeof(SRC_TYPE)
@@:
  test $Count, 1
  jz @F
  $$Diff1 4, 5, 3, $pSrc
  vaddpd xmm0, xmm0, xmm4
  vmulsd xmm4, xmm4, xmm4
  vaddpd xmm1, xmm1, xmm4
@@:
  $$Reduce2 0, 4
  $$Reduce2 1, 4

  ;Var = (D2*N-D^2)/N^2
if TARGET_BITNESS eq 32
  $$LoadN 4, [esp + 8 + 8]
else
  mov [rsp + 16], rdx                                   ;Shadow space
  $$LoadN 4, [rsp + 16]
endif
  vmulsd xmm1, xmm1, xmm4
  vmulsd xmm0, xmm0, xmm0
  vsubsd xmm1, xmm1, xmm0
  vmulsd xmm4, xmm4, xmm4
  vdivsd xmm1, xmm1, xmm4
  $$MxCsrLeave
  vzeroupper
  jnz @@Scalar
if TARGET_BITNESS eq 32
  mov ecx, [esp + 12]
  vmovsd REAL8 ptr [ecx], xmm1
  mov eax, TRUE
  ret 12
else
  vmovsd REAL8 ptr [r8], xmm1
  mov eax, TRUE
  ret
endif

@@Scalar:
  jmp $$ScalarProc                                      ;The arguments are unchanged
ProcName endp

OPTION PROC:DEFAULT
