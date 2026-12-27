; ==================================================================================================
; Title:      CalcVariance_SSE2_XP.inc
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
% include &StatPath&Stat_SSE2_XP.inc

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
; Procedure:  CalcVarianceDW_SSE2 / CalcVarianceQW_SSE2 / CalcVarianceR4_SSE2 / CalcVarianceR8_SSE2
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
  xorpd xmm0, xmm0
  xorpd xmm1, xmm1
if SRC_IS_QWORD
  sub $Count, 2
  jb @@Tail

align ALIGN_CODE
@@Loop:
  $$Diff 4, 5, 3, $pSrc
  addpd xmm0, xmm4
  mulpd xmm4, xmm4
  addpd xmm1, xmm4
  add $pSrc, 2*sizeof(SRC_TYPE)
  sub $Count, 2
  jae @@Loop
else
  sub $Count, 4
  jb @@Tail

align ALIGN_CODE
@@Loop:
  $$Diff 4, 3, 3, $pSrc
  $$Diff 5, 3, 3, $pSrc + 2*sizeof(SRC_TYPE)
  movapd xmm3, xmm4
  addpd xmm3, xmm5
  mulpd xmm4, xmm4
  mulpd xmm5, xmm5
  addpd xmm0, xmm3
  addpd xmm4, xmm5
  add $pSrc, 4*sizeof(SRC_TYPE)
  addpd xmm1, xmm4
  sub $Count, 4
  jae @@Loop
endif

@@Tail:                                                 ;The lower bits of the count are still valid
if SRC_IS_QWORD eq 0
  test $Count, 2
  jz @F
  $$Diff 4, 5, 3, $pSrc
  addpd xmm0, xmm4
  mulpd xmm4, xmm4
  addpd xmm1, xmm4
  add $pSrc, 2*sizeof(SRC_TYPE)
@@:
endif
  test $Count, 1
  jz @F
  $$Diff1 4, 5, 3, $pSrc
  addpd xmm0, xmm4
  mulsd xmm4, xmm4
  addpd xmm1, xmm4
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
  mulsd xmm1, xmm4
  mulsd xmm0, xmm0
  subsd xmm1, xmm0
  mulsd xmm4, xmm4
  divsd xmm1, xmm4
  $$MxCsrLeave
  jnz @@Scalar
if TARGET_BITNESS eq 32
  mov ecx, [esp + 12]
  movsd REAL8 ptr [ecx], xmm1
  mov eax, TRUE
  ret 12
else
  movsd REAL8 ptr [r8], xmm1
  mov eax, TRUE
  ret
endif

@@Scalar:
  jmp $$ScalarProc                                      ;The arguments are unchanged
ProcName endp

OPTION PROC:DEFAULT
