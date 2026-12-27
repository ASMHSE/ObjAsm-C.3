; ==================================================================================================
; Title:      Stat_SSE2_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Macros and constants of the statistics procedures CalcVariancexx_SSE2 and
;                 SLR_Calc_xx_SSE2. Before including this file, define SRC_TYPE.
;               - Page safe: only values that belong to the array are read.
; ==================================================================================================


ifndef STAT_SSE2_CONST
STAT_SSE2_CONST equ 1
.const
align 16
STAT_SSE2_Magic   QWORD 2 dup(4530000080000000h)        ;High half: 2^84 + 2^63
STAT_SSE2_MagicLo QWORD 2 dup(4330000000000000h)        ;Low half: 2^52
STAT_SSE2_MaskLo  QWORD 2 dup(00000000FFFFFFFFh)
STAT_SSE2_Index   REAL8 0.0, 1.0
STAT_SSE2_Step    REAL8 2 dup(2.0)
STAT_SSE2_MagicC  REAL8 4530000080100000r               ;2^84 + 2^63 + 2^52
STAT_SSE2_One     REAL8 1.0
STAT_SSE2_Half    REAL8 0.5
STAT_SSE2_MxCsr   DWORD 1FA0h                           ;Default value and precision flag
endif

ifidn @SubStr(%SRC_TYPE, 1), <DWORD>
  $$TypeName textequ <DW>
  SRC_IS_QWORD = 0
elseifidn @SubStr(%SRC_TYPE, 1), <QWORD>
  $$TypeName textequ <QW>
  SRC_IS_QWORD = 1
elseifidn @SubStr(%SRC_TYPE, 1), <REAL4>
  $$TypeName textequ <R4>
  SRC_IS_QWORD = 0
else
  $$TypeName textequ <R8>
  SRC_IS_QWORD = 0
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$MxCsrEnter
; Purpose:    Make sure that MXCSR has its default value (round to nearest, all exceptions masked)
;             and that no exception flag is set, except for the precision flag. MXCSR is only
;             loaded if necessary, because changing it is slow on some CPUs.
; Arguments:  None.
; Return:     Nothing. xax, r10 and r11 are destroyed. On 32 bit, esp is decremented by 8.

$$MxCsrEnter macro
  local Ready

  if TARGET_BITNESS eq 32
    sub esp, 8
    stmxcsr DWORD ptr [esp]
    mov eax, [esp]
    or eax, 20h
    cmp eax, 1FA0h
  else
    stmxcsr DWORD ptr [rsp + 8]                         ;;Shadow space
    mov r10d, [rsp + 8]
    mov r11d, r10d
    or r11d, 20h
    cmp r11d, 1FA0h
  endif
  je Ready
  ldmxcsr STAT_SSE2_MxCsr
Ready:
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$MxCsrLeave
; Purpose:    Restore MXCSR, if more than the precision flag has changed.
; Arguments:  None.
; Return:     ZERO? = no exception occured (precision loss is ignored). xax and xdx (32 bit) or
;             r10 (64 bit) are destroyed.

$$MxCsrLeave macro
  local Ready

  if TARGET_BITNESS eq 32
    stmxcsr DWORD ptr [esp + 4]
    mov edx, [esp]
    mov eax, [esp + 4]
    or edx, 20h
    cmp eax, edx
    je Ready
    ldmxcsr DWORD ptr [esp]
  Ready:
    add esp, 8
  else
    mov [rsp + 8], r10d
    stmxcsr DWORD ptr [rsp + 16]
    mov eax, [rsp + 16]
    or r10d, 20h
    cmp eax, r10d
    je Ready
    ldmxcsr DWORD ptr [rsp + 8]
  Ready:
  endif
  test eax, 1Fh                                         ;;IE, DE, ZE, OE, UE
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$ToHalves
; Purpose:    Convert SQWORDs to 2 REAL8s: 2^84 + 2^63 + high half*2^32 and 2^52 + low half.
;             The difference to the halves of another value is exact.
; Arguments:  Arg1: Register number with the SQWORDs, receives the low halves.
;             Arg2: Register number that receives the high halves.
; Return:     Nothing.

$$ToHalves macro Lo:req, Hi:req
  movdqa xmm&Hi, xmm&Lo
  psrlq xmm&Hi, 32
  pxor xmm&Hi, xmmword ptr STAT_SSE2_Magic
  pand xmm&Lo, xmmword ptr STAT_SSE2_MaskLo
  por xmm&Lo, xmmword ptr STAT_SSE2_MagicLo
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$LoadY
; Purpose:    Load a single value and convert it to REAL8.
; Arguments:  Arg1: Register number that receives the value.
;             Arg2: Temporary register number (QWORDs only).
;             Arg3: Address.
; Return:     Nothing.

$$LoadY macro Dst:req, Tmp:req, Address:req
  ifidn $$TypeName, <QW>
    movq xmm&Tmp, QWORD ptr [Address]
    $$ToHalves Tmp, Dst
    subsd xmm&Dst, STAT_SSE2_MagicC
    addsd xmm&Dst, xmm&Tmp
  elseifidn $$TypeName, <R8>
    movsd xmm&Dst, REAL8 ptr [Address]
  elseifidn $$TypeName, <R4>
    movss xmm&Dst, REAL4 ptr [Address]
    cvtps2pd xmm&Dst, xmm&Dst
  else
    movd xmm&Dst, DWORD ptr [Address]
    cvtdq2pd xmm&Dst, xmm&Dst
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$LoadC
; Purpose:    Load the reference value c into all elements of register 2: the median of the first,
;             the middle and the last value of the array. With QWORDs register 2 receives the high
;             halves and the register KLo the low halves.
; Arguments:  Arg1: Register that points to the array.
;             Arg2: Register with the array count (> 0).
;             Arg3: Memory operand or register with the array count.
;             Arg4: Register number for the low halves.
; Return:     Nothing. The registers 3, 4 and 5 are destroyed.

$$LoadC macro pSrc:req, Cnt:req, xCount:req, KLo:req
  $$LoadY 2, 3, pSrc
  shr Cnt, 1
  $$LoadY 4, 3, pSrc + Cnt*sizeof(SRC_TYPE)
  mov Cnt, xCount
  $$LoadY 5, 3, pSrc + Cnt*sizeof(SRC_TYPE) - sizeof(SRC_TYPE)
  movapd xmm3, xmm2
  minsd xmm3, xmm4
  maxsd xmm2, xmm4
  minsd xmm2, xmm5
  maxsd xmm2, xmm3                                      ;;xmm2 = median
  if SRC_IS_QWORD
    movapd xmm5, xmm2
    addsd xmm2, REAL8 ptr STAT_SSE2_Magic               ;;Rounded to a multiple of 2^32
    movapd xmm4, xmm2
    subsd xmm4, REAL8 ptr STAT_SSE2_Magic
    subsd xmm5, xmm4                                    ;;Rest, exact
    addsd xmm5, REAL8 ptr STAT_SSE2_MagicLo
    unpcklpd xmm5, xmm5
    movapd xmm&KLo, xmm5
  endif
  unpcklpd xmm2, xmm2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Diff
; Purpose:    Load 2 values and subtract the reference value.
; Arguments:  Arg1: Register number that receives the differences.
;             Arg2: Temporary register number (QWORDs only).
;             Arg3: Register number of the low halves (QWORDs only).
;             Arg4: Address.
; Return:     Nothing.

$$Diff macro Dst:req, Tmp:req, KLo:req, Address:req
  ifidn $$TypeName, <QW>
    movdqu xmm&Tmp, xmmword ptr [Address]
    $$ToHalves Tmp, Dst
  elseifidn $$TypeName, <R8>
    movupd xmm&Dst, xmmword ptr [Address]
  elseifidn $$TypeName, <R4>
    cvtps2pd xmm&Dst, QWORD ptr [Address]
  else
    cvtdq2pd xmm&Dst, QWORD ptr [Address]
  endif
  subpd xmm&Dst, xmm2
  if SRC_IS_QWORD
    subpd xmm&Tmp, xmm&KLo
    addpd xmm&Dst, xmm&Tmp
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Diff1
; Purpose:    Load a single value and subtract the reference value.
; Arguments:  Arg1: Register number that receives the difference. The upper element is 0.
;             Arg2: Temporary register number (QWORDs only).
;             Arg3: Register number of the low halves (QWORDs only).
;             Arg4: Address.
; Return:     Nothing.

$$Diff1 macro Dst:req, Tmp:req, KLo:req, Address:req
  ifidn $$TypeName, <QW>
    movq xmm&Tmp, QWORD ptr [Address]
    $$ToHalves Tmp, Dst
    subsd xmm&Dst, xmm2
    subsd xmm&Tmp, xmm&KLo
    addsd xmm&Dst, xmm&Tmp
    movq xmm&Dst, xmm&Dst                               ;;Clear the upper element
  else
    ifidn $$TypeName, <R8>
      movsd xmm&Dst, REAL8 ptr [Address]
    elseifidn $$TypeName, <R4>
      movss xmm&Dst, REAL4 ptr [Address]
      cvtps2pd xmm&Dst, xmm&Dst
    else
      movd xmm&Dst, DWORD ptr [Address]
      cvtdq2pd xmm&Dst, xmm&Dst
    endif
    subsd xmm&Dst, xmm2
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Reduce2
; Purpose:    Add the upper to the lower element.
; Arguments:  Arg1: Register number.
;             Arg2: Temporary register number.
; Return:     Nothing.

$$Reduce2 macro Num:req, Tmp:req
  movapd xmm&Tmp, xmm&Num
  unpckhpd xmm&Tmp, xmm&Tmp
  addsd xmm&Num, xmm&Tmp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$LoadN
; Purpose:    Convert the array count to REAL8.
; Arguments:  Arg1: Register number.
;             Arg2: Memory operand, bitness sized.
; Return:     Nothing.

$$LoadN macro Num:req, Count:req
  xorpd xmm&Num, xmm&Num
  if TARGET_BITNESS eq 32
    cvtsi2sd xmm&Num, DWORD ptr Count
  else
    cvtsi2sd xmm&Num, QWORD ptr Count
  endif
endm
