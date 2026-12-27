; ==================================================================================================
; Title:      SLR_Calc_SCL_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Common code of SLR_Calc_AB_xx_SCL and SLR_Calc_AB_MSE_xx_SCL.
;                 Before including this file, define ProcName, SRC_TYPE and SLR_MSE (0 or 1).
; ==================================================================================================


ifndef StatPath
  StatPath catstr ObjMemPath, <Common\>
endif
% include &StatPath&Stat_SCL_XP.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  SLR_Calc_AB_DW_SCL / SLR_Calc_AB_QW_SCL / SLR_Calc_AB_R4_SCL / SLR_Calc_AB_R8_SCL
;             SLR_Calc_AB_MSE_DW_SCL / _QW_SCL / _R4_SCL / _R8_SCL
; Purpose:    Calculate the Slope (A) and Intercept (B) values of the linear equation y = A*x + B
;             that minimize mean squared error (MSE). _MSE_ calculates the MSE too.
; Arguments:  Arg1: -> SLR_DATA structure, prepared with SLR_Init.
; Return:     eax = TRUE is succeeded, otherwise FALSE.
; Links:      https://en.wikipedia.org/wiki/Simple_linear_regression
; Notes:      X ranges from [0..N-1].
;             If a FP exception occurs (invalid operation, denormal operand, zero divide, overflow),
;             the results are NaN.
;             This procedure requires 8 free FPU registers (6 without MSE).
;             The loop doesn't need x. DD is the sum of all intermediate values of D, therefore
;             W = N*((N+1)*D/2 - DD).
; Formulas:   A = W/Q
;             B = c + (D-A*X)/N
;             MSE = (D2*N - D^2 - A*W)/N^2
;             where D: Sum(y-c), D2: Sum((y-c)^2), W: N*Sum((x-(N-1)/2)*(y-c)),
;             c: median of the first, the middle and the last value. Subtracting it avoids that the
;             significant digits get lost if the values are large compared to their deviation.
;             Rounding errors can't make the MSE negative.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pSlrData:PSLR_DATA
  ?mov ecx, [esp + 4]                                   ;xcx -> SLR_DATA
  test xcx, xcx
  jz @@Exit
  mov xdx, [xcx].SLR_DATA.pData
  test xdx, xdx
  jz @@Error
  cmp [xcx].SLR_DATA.xCount, 1
  jbe @@Error                                           ;At least 2 values are needed

  ;Clear pending exceptions only if needed. Setting the precision flag again is slow on some CPUs.
  fnstsw ax
  test eax, MASK(fOverflow) or MASK(fZeroDiv) or MASK(fDenorm) or MASK(fInvOp)
  jz @F
  fclex
@@:
  mov xax, [xcx].SLR_DATA.xCount

  ;c = median of the first, the middle and the last value
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xdx]        ;   y1
  else
    fild SRC_TYPE ptr [xdx]       ;   y1
  endif
  shr xax, 1
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xdx + xax*sizeof(SRC_TYPE)] ; y2   ,   y1
  else
    fild SRC_TYPE ptr [xdx + xax*sizeof(SRC_TYPE)] ; y2   ,   y1
  endif
  fucomi st(0), st(1)             ;   y2   ,   y1
  fld st(0)                       ;   y2   ,   y2   ,   y1
  fcmovnbe st(0), st(2)           ;  min   ,   y2   ,   y1
  fxch st(1)                      ;   y2   ,  min   ,   y1
  fcmovbe st(0), st(2)            ;  max   ,  min   ,   y1
  mov xax, [xcx].SLR_DATA.xCount
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xdx + xax*sizeof(SRC_TYPE) - sizeof(SRC_TYPE)] ; y3   ,  max   ,  min   ,   y1
  else
    fild SRC_TYPE ptr [xdx + xax*sizeof(SRC_TYPE) - sizeof(SRC_TYPE)] ; y3   ,  max   ,  min   ,   y1
  endif
  fucomi st(0), st(1)             ;   y3   ,  max   ,  min   ,   y1
  fcmovnbe st(0), st(1)           ;   t    ,  max   ,  min   ,   y1     t = min(y3, max)
  fucomi st(0), st(2)             ;   t    ,  max   ,  min   ,   y1
  fcmovb st(0), st(2)             ;   c    ,  max   ,  min   ,   y1     c = max(t, min)
  fstp st(3)                      ;  max   ,  min   ,   c
  fstp st(0)                      ;  min   ,   c
  fstp st(0)                      ;   c

if (SRC_KIND eq 4) and (TARGET_BITNESS eq 64)
  ;Exact integer calculation with u = y + 2^31, therefore all sums are unsigned.
  ;The reference value is subtracted from the sums after the loop.
  mov r8, rax
  shr r8, 31
  jnz @@Float                                           ;Too many values for this method
  fist DWORD ptr [rsp + 24]       ;   c                       Exact
  mov [rsp + 8], rcx                                    ;-> SLR_DATA
  lea rax, [rdx + rax*sizeof(DWORD)]
  mov [rsp + 16], rax                                   ;-> End of the array
  xor r8d, r8d                                          ;D
  xor r9d, r9d                                          ;r10::r9 = DD
  xor r10d, r10d
if SLR_MSE
  xor ecx, ecx                                          ;r11::rcx = D2
  xor r11d, r11d
endif

align ALIGN_CODE
@@LoopInt:
  mov eax, [rdx]
  add rdx, sizeof(DWORD)                                ;Goto next value
  xor eax, 80000000h                                    ;rax = u
  add r8, rax                                           ;Cummulate u on D
  add r9, r8                                            ;Cummulate D on DD
  adc r10, 0
if SLR_MSE
  imul rax, rax                                         ;u^2 < 2^64
  add rcx, rax                                          ;Cummulate u^2 on D2
  adc r11, 0
endif
  cmp rdx, [rsp + 16]
  jne @@LoopInt

  mov eax, [rsp + 24]
  xor eax, 80000000h                                    ;rax = k = c + 2^31
  mov [rsp + 24], rax
if SLR_MSE
  mul r8
  sub rcx, rax
  sbb r11, rdx                                          ;D2 - k*D
endif
  mov rax, [rsp + 8]
  mov rax, [rax].SLR_DATA.xCount
  lea rdx, [rax + 1]
  imul rdx, rax                                         ;N*(N+1) < 2^63
  imul rax, [rsp + 24]                                  ;N*k < 2^63
  sub r8, rax                                           ;r8 = Sum(y-c) = D - N*k
  mov rax, rdx
  shr rax, 1
  mul QWORD ptr [rsp + 24]
  sub r9, rax
  sbb r10, rdx                                          ;DD - k*N*(N+1)/2
if SLR_MSE
  mov rax, [rsp + 24]
  imul r8
  sub rcx, rax
  sbb r11, rdx                                          ;Sum((y-c)^2) = D2 - k*D - k*(D - N*k)
  $$FldInt128 rcx, r11, 16, 24    ;   D2   ,   c
  fxch st(1)                      ;   c    ,   D2
endif
  $$FldInt128 r9, r10, 16, 24     ;   DD   ,   c    ,   D2
  mov [rsp + 16], r8
  fild QWORD ptr [rsp + 16]       ;   D    ,   DD   ,   c    ,   D2
  mov rcx, [rsp + 8]                                    ;rcx -> SLR_DATA
  jmp @@Calc

@@Float:
endif

if (SRC_KIND eq 0) and (SLR_MSE eq 0)
  ;The values with even and odd index are summed up separately, so that the CPU doesn't have to
  ;wait for the result of the previous addition. 1 = even, 2 = odd index.
  fldz                            ;  DD2   ,   c
  fldz                            ;   D2   ,  DD2   ,   c
  fldz                            ;  DD1   ,   D2   ,  DD2   ,   c
  fldz                            ;   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  shr xax, 1                                            ;Number of pairs (> 0)

align ALIGN_CODE
@@LoopPair:
  fld SRC_TYPE ptr [xdx]          ;   y    ,   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  fsub st(0), st(5)               ;   d    ,   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  faddp st(1), st(0)              ;   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  fadd st(1), st(0)               ;   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  fld SRC_TYPE ptr [xdx + sizeof(SRC_TYPE)] ; y ,   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  fsub st(0), st(5)               ;   d    ,   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  add xdx, 2*sizeof(SRC_TYPE)                           ;Goto next pair
  faddp st(3), st(0)              ;   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  fld st(2)                       ;   D2   ,   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  dec xax                                               ;Decrement counter
  faddp st(4), st(0)              ;   D1   ,  DD1   ,   D2   ,  DD2   ,   c
  jnz @@LoopPair

  ;D = D1 + D2, DD = 2*(DD1 + DD2) - D2
  fxch st(3)                      ;  DD2   ,  DD1   ,   D2   ,   D1   ,   c
  faddp st(1), st(0)              ;DD1+DD2 ,   D2   ,   D1   ,   c
  fadd st(0), st(0)               ;2*(...) ,   D2   ,   D1   ,   c
  fsub st(0), st(1)               ;   DD   ,   D2   ,   D1   ,   c
  fxch st(2)                      ;   D1   ,   D2   ,   DD   ,   c
  faddp st(1), st(0)              ;   D    ,   DD   ,   c
  test DWORD ptr [xcx].SLR_DATA.xCount, 1
  jz @@Calc
  mov eax, 1                                            ;The last value is added by the next loop
else
if SLR_MSE
  fldz                            ;   D2   ,   c
  fxch st(1)                      ;   c    ,   D2
endif
  fldz                            ;   DD   ,   c    ,   D2
  fldz                            ;   D    ,   DD   ,   c    ,   D2
endif

align ALIGN_CODE
@@Loop:
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xdx]        ;   y    ,   D    ,   DD   ,   c    ,   D2
  else
    fild SRC_TYPE ptr [xdx]       ;   y    ,   D    ,   DD   ,   c    ,   D2
  endif
  fsub st(0), st(3)               ;   d    ,   D    ,   DD   ,   c    ,   D2
  add xdx, sizeof(SRC_TYPE)       ;Goto next value
if SLR_MSE
  fld st(0)                       ;   d    ,   d    ,   D    ,   DD   ,   c    ,   D2
  fmul st(0), st(0)               ;  d^2   ,   d    ,   D    ,   DD   ,   c    ,   D2
  faddp st(5), st(0)              ;   d    ,   D    ,   DD   ,   c    ,   D2
endif
  faddp st(1), st(0)              ;   D    ,   DD   ,   c    ,   D2     Cummulate d on D
  dec xax                         ;Decrement counter
  fadd st(1), st(0)               ;   D    ,   DD   ,   c    ,   D2     Cummulate D on DD
  jnz @@Loop

@@Calc:
if TARGET_BITNESS eq 32
  fild DWORD ptr [ecx].SLR_DATA.xCount ;   N    ,   D    ,   DD   ,   c    ,   D2
else
  fild QWORD ptr [rcx].SLR_DATA.xCount ;   N    ,   D    ,   DD   ,   c    ,   D2
endif
  fld1                            ;   1    ,   N    ,   D    ,   DD   ,   c    ,   D2
  fadd st(0), st(1)               ;  N+1   ,   N    ,   D    ,   DD   ,   c    ,   D2
  fmul st(0), st(2)               ;(N+1)*D ,   N    ,   D    ,   DD   ,   c    ,   D2
  fmul STAT_SCL_Half               ;(N+1)D/2,   N    ,   D    ,   DD   ,   c    ,   D2
  fsubrp st(3), st(0)             ;   N    ,   D    ,  W/N   ,   c    ,   D2
  fmul st(2), st(0)               ;   N    ,   D    ,   W    ,   c    ,   D2
  fld st(2)                       ;   W    ,   N    ,   D    ,   W    ,   c    ,   D2
  fdiv [xcx].SLR_DATA.r8Q         ;   A    ,   N    ,   D    ,   W    ,   c    ,   D2
  fld [xcx].SLR_DATA.r8X          ;   X    ,   A    ,   N    ,   D    ,   W    ,   c    ,   D2
  fmul st(0), st(1)               ;  A*X   ,   A    ,   N    ,   D    ,   W    ,   c    ,   D2
  fsubr st(0), st(3)              ; D-A*X  ,   A    ,   N    ,   D    ,   W    ,   c    ,   D2
  fdiv st(0), st(2)               ;(D-AX)/N,   A    ,   N    ,   D    ,   W    ,   c    ,   D2
  fadd st(0), st(5)               ;   B    ,   A    ,   N    ,   D    ,   W    ,   c    ,   D2
if SLR_MSE
  fld st(2)                       ;   N    ,   B    ,   A    ,   N    ,   D    ,   W    ,   c    ,   D2
  fmulp st(7), st(0)              ;   B    ,   A    ,   N    ,   D    ,   W    ,   c    ,  D2*N
  fxch st(3)                      ;   D    ,   A    ,   N    ,   B    ,   W    ,   c    ,  D2*N
  fmul st(0), st(0)               ;  D^2   ,   A    ,   N    ,   B    ,   W    ,   c    ,  D2*N
  fsubp st(6), st(0)              ;   A    ,   N    ,   B    ,   W    ,   c    ,D2*N-D^2
  fmul st(3), st(0)               ;   A    ,   N    ,   B    ,  A*W   ,   c    ,D2*N-D^2
  fxch st(3)                      ;  A*W   ,   N    ,   B    ,   A    ,   c    ,D2*N-D^2
  fsubp st(5), st(0)              ;   N    ,   B    ,   A    ,   c    ,MSE*N^2
  fmul st(0), st(0)               ;  N^2   ,   B    ,   A    ,   c    ,MSE*N^2
  fdivp st(4), st(0)              ;   B    ,   A    ,   c    ,   MSE
endif

  ;Check for FPU exceptions
  fstsw ax
  test eax, MASK(fOverflow) or MASK(fZeroDiv) or MASK(fDenorm) or MASK(fInvOp)
  jnz @@Exception
  fstp [xcx].SLR_DATA.r8Intercept ;   A    , ...
  fstp [xcx].SLR_DATA.r8Slope     ;   c    ,   MSE   or   N    ,   D    ,   W    ,   c
if SLR_MSE
  fstp st(0)                      ;  MSE
  fldz                            ;   0    ,   MSE
  fucomip st(0), st(1)            ;  MSE
  jbe @F                                                ;Not negative or NaN
  fstp st(0)
  fldz                                                  ;Rounding errors only
@@:
  fstp [xcx].SLR_DATA.r8MSE
else
  fUnload 4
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

@@Exception:
  fclex
if SLR_MSE
  fUnload 4
else
  fUnload 6
endif
@@Error:
if TARGET_BITNESS eq 32
  mov edx, R4_NAN
  mov DWORD ptr [ecx].SLR_DATA.r8Slope, 0               ;Fill lower part of REAL8 with 0
  mov DWORD ptr [ecx + sizeof(DWORD)].SLR_DATA.r8Slope, edx
  mov DWORD ptr [ecx].SLR_DATA.r8Intercept, 0
  mov DWORD ptr [ecx + sizeof(DWORD)].SLR_DATA.r8Intercept, edx
  mov DWORD ptr [ecx].SLR_DATA.r8MSE, 0
  mov DWORD ptr [ecx + sizeof(DWORD)].SLR_DATA.r8MSE, edx
else
  mov rdx, R8_NAN
  mov [rcx].SLR_DATA.r8Slope, rdx
  mov [rcx].SLR_DATA.r8Intercept, rdx
  mov [rcx].SLR_DATA.r8MSE, rdx
endif
@@Exit:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
