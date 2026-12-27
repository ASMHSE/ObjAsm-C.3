; ==================================================================================================
; Title:      SLR_Calc_SSE2_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Common code of SLR_Calc_AB_xx_SSE2 and SLR_Calc_AB_MSE_xx_SSE2.
;                 Before including this file, define ProcName, SRC_TYPE and SLR_MSE (0 or 1).
;               - Page safe: only values that belong to the array are read.
; ==================================================================================================


ifndef StatPath
  StatPath catstr ObjMemPath, <Common\>
endif
% include &StatPath&Stat_SSE2_XP.inc

;Register usage: 0 = D, 1 = W/N, 2 = c (QWORD: high halves), 3 = x - (N-1)/2, 4, 5 = temporary,
;                6 = temporary (QWORD: low halves of c), 7 = D2 (MSE only)

; --------------------------------------------------------------------------------------------------
; Procedure:  SLR_Calc_AB_DW_SSE2 / SLR_Calc_AB_QW_SSE2 / SLR_Calc_AB_R4_SSE2 / SLR_Calc_AB_R8_SSE2
;             SLR_Calc_AB_MSE_DW_SSE2 / _QW_SSE2 / _R4_SSE2 / _R8_SSE2
; Purpose:    Calculate the Slope (A) and Intercept (B) values of the linear equation y = A*x + B
;             that minimize mean squared error (MSE). _MSE_ calculates the MSE too.
; Arguments:  Arg1: -> SLR_DATA structure, prepared with SLR_Init.
; Return:     eax = TRUE is succeeded, otherwise FALSE.
; Links:      https://en.wikipedia.org/wiki/Simple_linear_regression
; Notes:      X ranges from [0..N-1].
;             If a FP exception occurs (invalid operation, denormal operand, zero divide, overflow),
;             the results are NaN.
;             If one of these exceptions or an underflow occurs, the work is left to the _SCL
;             procedure, whose exponent range is larger. So all variants return the same.
;             MXCSR is preserved, except for the precision flag.
; Formulas:   A = W/Q
;             B = c + (D-A*X)/N
;             MSE = (D2*N - D^2 - A*W)/N^2
;             where D: Sum(y-c), D2: Sum((y-c)^2), W: N*Sum((x-(N-1)/2)*(y-c)),
;             c: median of the first, the middle and the last value. Subtracting it avoids that the
;             significant digits get lost if the values are large compared to their deviation.
;             Rounding errors can't make the MSE negative.

if SLR_MSE
  $$ScalarProc catstr <SLR_Calc_AB_MSE_>, $$TypeName, <_SCL>
else
  $$ScalarProc catstr <SLR_Calc_AB_>, $$TypeName, <_SCL>
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pSlrData:PSLR_DATA
  ?mov ecx, [esp + 4]                                   ;xcx -> SLR_DATA
  test xcx, xcx
  jz @@Scalar
  mov xdx, [xcx].SLR_DATA.xCount                        ;xdx = Array count
  cmp [xcx].SLR_DATA.pData, NULL
  je @@Scalar
  cmp xdx, 1
  jbe @@Scalar                                          ;At least 2 values are needed
  $$MxCsrEnter
  mov xax, [xcx].SLR_DATA.pData                         ;xax -> Array
if TARGET_BITNESS eq 64                                 ;xmm6 and xmm7 are non-volatile
  movups xmmword ptr [rsp + 8], xmm6                    ;Shadow space
  if SLR_MSE
    movups xmmword ptr [rsp + 24], xmm7
  endif
endif
  $$LoadC xax, xdx, [xcx].SLR_DATA.xCount, 6
  $$LoadN 4, [xcx].SLR_DATA.xCount                      ;x begins with -(N-1)/2, so that Sum(x) = 0
  movsd xmm3, STAT_SSE2_One
  subsd xmm3, xmm4
  mulsd xmm3, STAT_SSE2_Half
  unpcklpd xmm3, xmm3
  addpd xmm3, xmmword ptr STAT_SSE2_Index
  xorpd xmm0, xmm0
  xorpd xmm1, xmm1
if SLR_MSE
  xorpd xmm7, xmm7
endif
if SRC_IS_QWORD
  sub xdx, 2
  jb @@Tail

align ALIGN_CODE
@@Loop:
  $$Diff 4, 5, 6, xax
  addpd xmm0, xmm4
  movapd xmm5, xmm4
  mulpd xmm5, xmm3
if SLR_MSE
  mulpd xmm4, xmm4
endif
  addpd xmm1, xmm5
if SLR_MSE
  addpd xmm7, xmm4
endif
  addpd xmm3, xmmword ptr STAT_SSE2_Step
  add xax, 2*sizeof(SRC_TYPE)
  sub xdx, 2
  jae @@Loop
else
  sub xdx, 4
  jb @@Tail

align ALIGN_CODE
@@Loop:
  $$Diff 4, 6, 6, xax
  $$Diff 5, 6, 6, xax + 2*sizeof(SRC_TYPE)
  movapd xmm6, xmm4
  addpd xmm6, xmm5
  addpd xmm0, xmm6
if SLR_MSE
  movapd xmm6, xmm4
  mulpd xmm6, xmm3
  addpd xmm3, xmmword ptr STAT_SSE2_Step
  mulpd xmm4, xmm4
  addpd xmm7, xmm4
  movapd xmm4, xmm5
  mulpd xmm4, xmm3
  addpd xmm3, xmmword ptr STAT_SSE2_Step
  mulpd xmm5, xmm5
  addpd xmm6, xmm4
  addpd xmm7, xmm5
  addpd xmm1, xmm6
else
  mulpd xmm4, xmm3
  addpd xmm3, xmmword ptr STAT_SSE2_Step
  mulpd xmm5, xmm3
  addpd xmm3, xmmword ptr STAT_SSE2_Step
  addpd xmm4, xmm5
  addpd xmm1, xmm4
endif
  add xax, 4*sizeof(SRC_TYPE)
  sub xdx, 4
  jae @@Loop
endif

@@Tail:                                                 ;The lower bits of the count are still valid
if SRC_IS_QWORD eq 0
  test edx, 2
  jz @F
  $$Diff 4, 5, 6, xax
  addpd xmm0, xmm4
  movapd xmm5, xmm4
  mulpd xmm5, xmm3
if SLR_MSE
  mulpd xmm4, xmm4
endif
  addpd xmm1, xmm5
if SLR_MSE
  addpd xmm7, xmm4
endif
  addpd xmm3, xmmword ptr STAT_SSE2_Step
  add xax, 2*sizeof(SRC_TYPE)
@@:
endif
  test edx, 1
  jz @F
  $$Diff1 4, 5, 6, xax
  addpd xmm0, xmm4
  movapd xmm5, xmm4
  mulpd xmm5, xmm3
if SLR_MSE
  mulpd xmm4, xmm4
endif
  addpd xmm1, xmm5
if SLR_MSE
  addpd xmm7, xmm4
endif
@@:
  $$Reduce2 0, 4
  $$Reduce2 1, 4
if SLR_MSE
  $$Reduce2 7, 4
endif

if SRC_IS_QWORD
  subsd xmm2, REAL8 ptr STAT_SSE2_MagicC
  addsd xmm2, xmm6                                      ;c = high half + low half
endif
  $$LoadN 4, [xcx].SLR_DATA.xCount                      ;xmm4 = N
  mulsd xmm1, xmm4                                      ;xmm1 = W
if SLR_MSE
  mulsd xmm7, xmm4
  movapd xmm5, xmm0
  mulsd xmm5, xmm0
  subsd xmm7, xmm5                                      ;xmm7 = D2*N - D^2
endif
  movapd xmm5, xmm1
  divsd xmm5, [xcx].SLR_DATA.r8Q                ;xmm5 = A
if SLR_MSE
  mulsd xmm1, xmm5
  subsd xmm7, xmm1                                      ;xmm7 = MSE*N^2
else
  movapd xmm1, xmm0
  subsd xmm1, xmm1                                      ;Invalid operation if D is infinite
endif
  movsd xmm3, [xcx].SLR_DATA.r8X
  mulsd xmm3, xmm5
  subsd xmm0, xmm3
  divsd xmm0, xmm4
  addsd xmm0, xmm2                                      ;xmm0 = B
if SLR_MSE
  mulsd xmm4, xmm4
  divsd xmm7, xmm4
  xorpd xmm3, xmm3
  maxsd xmm3, xmm7                                      ;xmm3 = MSE, not negative
endif
if TARGET_BITNESS eq 64
  movups xmm6, xmmword ptr [rsp + 8]
  if SLR_MSE
    movups xmm7, xmmword ptr [rsp + 24]
  endif
endif
  $$MxCsrLeave
  jnz @@Scalar
  movsd [xcx].SLR_DATA.r8Slope, xmm5
  movsd [xcx].SLR_DATA.r8Intercept, xmm0
if SLR_MSE
  movsd [xcx].SLR_DATA.r8MSE, xmm3
else
  if TARGET_BITNESS eq 32
    mov DWORD ptr [ecx].SLR_DATA.r8MSE, 0
    mov DWORD ptr [ecx + sizeof(DWORD)].SLR_DATA.r8MSE, R4_NAN
  else
    mov rax, R8_NAN
    mov [rcx].SLR_DATA.r8MSE, rax
  endif
endif
  mov eax, TRUE
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

@@Scalar:
  jmp $$ScalarProc                                      ;The arguments are unchanged
ProcName endp

OPTION PROC:DEFAULT
