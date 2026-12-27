; ==================================================================================================
; Title:      CalcVariance_SCL_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Before including this file, define ProcName and SRC_TYPE.
; ==================================================================================================


ifndef StatPath
  StatPath catstr ObjMemPath, <Common\>
endif
% include &StatPath&Stat_SCL_XP.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  CalcVarianceDW_SCL / CalcVarianceQW_SCL / CalcVarianceR4_SCL / CalcVarianceR8_SCL
; Purpose:    Calculate the population variance of an array.
; Arguments:  Arg1: -> Array of SDWORDs, SQWORDs, REAL4s or REAL8s.
;             Arg2: Array count.
;             Arg3: -> REAL8 Variance.
; Return:     eax = TRUE is succeeded, otherwise FALSE.
; Links:      https://en.wikipedia.org/wiki/Algorithms_for_calculating_variance
; Notes:      If a FP exception occurs (invalid operation, denormal operand, zero divide, overflow),
;             the result is NaN.
;             This procedure requires 4 free FPU registers.
; Formulas:   Var = (D2*N-D^2)/N^2
;             where D: Sum(y-c), D2: Sum((y-c)^2), c: reference value, N: Array size.
;             c is the median of the first, the middle and the last value. Subtracting it doesn't
;             change the variance, but avoids that the significant digits get lost if the values
;             are large compared to their deviation.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pArray:POINTER, xCount:XWORD, pVariance:POINTER
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> Array
  mov edx, [esp + 12]                                   ;edx -> Variance
  cmp DWORD ptr [esp + 8], 0                            ;xCount
else
  mov [rsp + 16], rdx                                   ;Shadow space, used to load N
  test rdx, rdx                                         ;xCount
  mov rdx, r8                                           ;rdx -> Variance
endif
  jz @@Error                                            ;Don't read the first value

  ;Clear pending exceptions only if needed. Setting the precision flag again is slow on some CPUs.
  fnstsw ax
  test eax, MASK(fOverflow) or MASK(fZeroDiv) or MASK(fDenorm) or MASK(fInvOp)
  jz @F
  fclex
@@:
if TARGET_BITNESS eq 32
  mov eax, [esp + 8]                                    ;eax = xCount
else
  mov rax, [rsp + 16]                                   ;rax = xCount
endif

  ;c = median of the first, the middle and the last value
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xcx]        ;   y1
  else
    fild SRC_TYPE ptr [xcx]       ;   y1
  endif
  shr xax, 1
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xcx + xax*sizeof(SRC_TYPE)] ; y2   ,   y1
  else
    fild SRC_TYPE ptr [xcx + xax*sizeof(SRC_TYPE)] ; y2   ,   y1
  endif
  fucomi st(0), st(1)             ;   y2   ,   y1
  fld st(0)                       ;   y2   ,   y2   ,   y1
  fcmovnbe st(0), st(2)           ;  min   ,   y2   ,   y1
  fxch st(1)                      ;   y2   ,  min   ,   y1
  fcmovbe st(0), st(2)            ;  max   ,  min   ,   y1
if TARGET_BITNESS eq 32
  mov eax, [esp + 8]
else
  mov rax, [rsp + 16]
endif
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xcx + xax*sizeof(SRC_TYPE) - sizeof(SRC_TYPE)] ; y3   ,  max   ,  min   ,   y1
  else
    fild SRC_TYPE ptr [xcx + xax*sizeof(SRC_TYPE) - sizeof(SRC_TYPE)] ; y3   ,  max   ,  min   ,   y1
  endif
  fucomi st(0), st(1)             ;   y3   ,  max   ,  min   ,   y1
  fcmovnbe st(0), st(1)           ;   t    ,  max   ,  min   ,   y1     t = min(y3, max)
  fucomi st(0), st(2)             ;   t    ,  max   ,  min   ,   y1
  fcmovb st(0), st(2)             ;   c    ,  max   ,  min   ,   y1     c = max(t, min)
  fstp st(3)                      ;  max   ,  min   ,   c
  fstp st(0)                      ;  min   ,   c
  fstp st(0)                      ;   c

if SRC_KIND eq 4
  if TARGET_BITNESS eq 64
    ;Exact integer calculation. V = D2*N-D^2 is smaller than 2^126 and doesn't depend on c.
    mov r9, rax
    shr r9, 32
    jnz @@Float                                         ;Too many values for 128 bit integers
    fstp st(0)                                          ;c is not needed
    lea rcx, [rcx + rax*sizeof(DWORD)]                  ;rcx -> End of the array
    neg rax                                             ;Index [-N..-1]
    xor r8d, r8d                                        ;D
    xor r10d, r10d                                      ;D2, low half
    xor r11d, r11d                                      ;D2, high half

  align ALIGN_CODE
  @@LoopInt:
    movsxd r9, DWORD ptr [rcx + rax*sizeof(DWORD)]      ;y
    add r8, r9                                          ;Cummulate y on D
    imul r9, r9                                         ;y^2 <= 2^62
    add r10, r9                                         ;Cummulate y^2 on D2
    adc r11, 0
    inc rax                                             ;Goto next value
    jnz @@LoopInt

    mov rcx, rdx                                        ;rcx -> Variance
    mov r9, [rsp + 16]                                  ;r9 = N
    imul r11, r9
    mov rax, r10
    mul r9
    add r11, rdx                                        ;r11::rax = D2*N
    mov r10, rax
    mov rax, r8
    imul r8                                             ;rdx::rax = D^2
    sub r10, rax
    sbb r11, rdx                                        ;r11::r10 = V
    mov rdx, rcx                                        ;rdx -> Variance
    $$FldInt128 r10, r11, 8, 24   ;   V
    fild QWORD ptr [rsp + 16]     ;   N    ,   V
    jmp @@Divide

  @@Float:
  else
    ;D is calculated with integers: D = Sum(y) - N*c. This is exact and relieves the FPU adder.
    push ebx
    push esi
    push edi
    fist DWORD ptr [esp + 16]                           ;c (exact), replaces pArray
    fldz                          ;   D2   ,   c
    fxch st(1)                    ;   c    ,   D2
    lea ecx, [ecx + eax*sizeof(DWORD)]                  ;ecx -> End of the array
    mov ebx, eax
    neg ebx                                             ;Index [-N..-1]
    xor esi, esi                                        ;edi::esi = Sum(y)
    xor edi, edi

  align ALIGN_CODE
  @@LoopInt:
    mov eax, [ecx + ebx*sizeof(DWORD)]
    fild DWORD ptr [ecx + ebx*sizeof(DWORD)] ;y  ,   c    ,   D2
    cdq
    fsub st(0), st(1)             ;   d    ,   c    ,   D2
    add esi, eax                                        ;Cummulate y on Sum(y)
    adc edi, edx
    fmul st(0), st(0)             ;  d^2   ,   c    ,   D2
    inc ebx                                             ;Goto next value
    faddp st(2), st(0)            ;   c    ,   D2             Cummulate d^2 on D2
    jnz @@LoopInt

    fstp st(0)                    ;   D2
    mov eax, [esp + 16]                                 ;c
    imul DWORD ptr [esp + 20]                           ;edx::eax = N*c
    sub esi, eax
    sbb edi, edx                                        ;edi::esi = D
    push edi
    push esi
    fild QWORD ptr [esp]          ;   D    ,   D2
    add esp, 8
    pop edi
    pop esi
    pop ebx
    mov edx, [esp + 12]                                 ;edx -> Variance
    jmp @@Calc
  endif
elseif SRC_KIND eq 8
  ;D is calculated with integers: D = Sum(y) - N*c. This is exact and relieves the FPU adder.
  if TARGET_BITNESS eq 64
    mov [rsp + 24], rdx                                 ;-> Variance
    fld st(0)                     ;   c    ,   c
    fistp QWORD ptr [rsp + 8]     ;   c                       Exact
    fldz                          ;   D2   ,   c
    fxch st(1)                    ;   c    ,   D2
    lea rcx, [rcx + rax*sizeof(QWORD)]                  ;rcx -> End of the array
    neg rax                                             ;Index [-N..-1]
    xor r8d, r8d                                        ;r9::r8 = Sum(y)
    xor r9d, r9d

  align ALIGN_CODE
  @@LoopInt:
    mov r10, [rcx + rax*sizeof(QWORD)]
    fild QWORD ptr [rcx + rax*sizeof(QWORD)] ;y  ,   c    ,   D2
    mov r11, r10
    sar r11, 63
    fsub st(0), st(1)             ;   d    ,   c    ,   D2
    add r8, r10                                         ;Cummulate y on Sum(y)
    adc r9, r11
    fmul st(0), st(0)             ;  d^2   ,   c    ,   D2
    inc rax                                             ;Goto next value
    faddp st(2), st(0)            ;   c    ,   D2             Cummulate d^2 on D2
    jnz @@LoopInt

    fstp st(0)                    ;   D2
    mov rax, [rsp + 8]                                  ;c
    imul QWORD ptr [rsp + 16]                           ;rdx::rax = N*c
    sub r8, rax
    sbb r9, rdx                                         ;r9::r8 = D
    mov rdx, [rsp + 24]                                 ;rdx -> Variance
    $$FldInt128 r8, r9, 8, 24     ;   D    ,   D2
    jmp @@Calc
  else
    push ebx
    push esi
    push edi
    push ebp
    sub esp, 12
    fld st(0)                     ;   c    ,   c
    fistp QWORD ptr [esp]         ;   c                       Exact
    fldz                          ;   D2   ,   c
    fxch st(1)                    ;   c    ,   D2
    lea ecx, [ecx + eax*sizeof(QWORD)]                  ;ecx -> End of the array
    mov ebp, eax
    neg ebp                                             ;Index [-N..-1]
    xor esi, esi                                        ;ebx::edi::esi = Sum(y + 2^63), unsigned
    xor edi, edi
    xor ebx, ebx

  align ALIGN_CODE
  @@LoopInt:
    mov edx, [ecx + ebp*sizeof(QWORD) + sizeof(DWORD)]
    fild QWORD ptr [ecx + ebp*sizeof(QWORD)] ;y  ,   c    ,   D2
    xor edx, 80000000h                                  ;y + 2^63
    add esi, [ecx + ebp*sizeof(QWORD)]                  ;Cummulate it
    fsub st(0), st(1)             ;   d    ,   c    ,   D2
    adc edi, edx
    adc ebx, 0
    fmul st(0), st(0)             ;  d^2   ,   c    ,   D2
    inc ebp                                             ;Goto next value
    faddp st(2), st(0)            ;   c    ,   D2             Cummulate d^2 on D2
    jnz @@LoopInt

    fstp st(0)                    ;   D2
    xor DWORD ptr [esp + sizeof(DWORD)], 80000000h      ;c + 2^63
    mov eax, [esp]
    mul DWORD ptr [esp + 36]                            ;N*(c + 2^63), low part
    sub esi, eax
    sbb edi, edx
    sbb ebx, 0
    mov eax, [esp + sizeof(DWORD)]
    mul DWORD ptr [esp + 36]                            ;N*(c + 2^63), high part
    sub edi, eax
    sbb ebx, edx                                        ;ebx::edi::esi = D
    mov [esp], esi
    mov [esp + 4], edi
    shr edi, 31                                         ;The lower 64 bits are loaded as signed
    add ebx, edi                                        ;  value, correct the upper 32 bits
    mov [esp + 8], ebx
    fild DWORD ptr [esp + 8]
    fmul STAT_SCL_2P64
    fild QWORD ptr [esp]
    faddp st(1), st(0)            ;   D    ,   D2
    add esp, 12
    pop ebp
    pop edi
    pop esi
    pop ebx
    mov edx, [esp + 12]                                 ;edx -> Variance
    jmp @@Calc
  endif
endif

if (SRC_KIND eq 0) or ((SRC_KIND eq 4) and (TARGET_BITNESS eq 64))
  fldz                            ;   D2   ,   c
  fldz                            ;   D    ,   D2   ,   c
  fxch st(2)                      ;   c    ,   D    ,   D2              D = D2 = 0

align ALIGN_CODE
@@Loop:
  ifidn @SubStr(%SRC_TYPE, 1, 1), <R>
    fld SRC_TYPE ptr [xcx]        ;   y    ,   c    ,   D    ,   D2
  else
    fild SRC_TYPE ptr [xcx]       ;   y    ,   c    ,   D    ,   D2
  endif
  fsub st(0), st(1)               ;   d    ,   c    ,   D    ,   D2
  add xcx, sizeof(SRC_TYPE)       ;Goto next value
  fadd st(2), st(0)               ;   d    ,   c    ,   D    ,   D2     Cummulate d on D
  fmul st(0), st(0)               ;  d^2   ,   c    ,   D    ,   D2
  dec xax                         ;Decrement counter
  faddp st(3), st(0)              ;   c    ,   D    ,   D2              Cummulate d^2 on D2
  jnz @@Loop

  fstp st(0)                      ;   D    ,   D2
endif

@@Calc:
if TARGET_BITNESS eq 32
  fild DWORD ptr [esp + 8]        ;   N    ,   D    ,   D2
else
  fild QWORD ptr [rsp + 16]       ;   N    ,   D    ,   D2
endif
  fmul st(2), st(0)               ;   N    ,   D    ,  D2*N
  fxch st(1)                      ;   D    ,   N    ,  D2*N
  fmul st(0), st(0)               ;  D^2   ,   N    ,  D2*N
  fsubp st(2), st(0)              ;   N    ,D2*N-D^2
@@Divide:
  fmul st(0), st(0)               ;  N^2   ,D2*N-D^2
  fdivp st(1), st(0)              ;  Var

  ;Check for FPU exceptions
  fstsw ax
  test eax, MASK(fOverflow) or MASK(fZeroDiv) or MASK(fDenorm) or MASK(fInvOp)
  jnz @@Exception
  fstp REAL8 ptr [xdx]
  mov eax, TRUE
if TARGET_BITNESS eq 32
  ret 12
else
  ret
endif

@@Exception:
  fclex
  fstp st(0)                                            ;Discard Var
@@Error:
if TARGET_BITNESS eq 32
  mov DWORD ptr [edx], 0
  mov DWORD ptr [edx + sizeof(DWORD)], R4_NAN
  xor eax, eax
  ret 12
else
  mov rax, R8_NAN
  mov [rdx], rax
  xor eax, eax
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
