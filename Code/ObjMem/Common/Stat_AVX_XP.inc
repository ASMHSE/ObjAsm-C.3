; ==================================================================================================
; Title:      Stat_AVX_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Macros and constants of the statistics procedures CalcVariancexx_AVX and
;                 SLR_Calc_xx_AVX. Before including this file, define SRC_TYPE.
;               - Page safe: only values that belong to the array are read.
; ==================================================================================================


ifndef STAT_AVX_CONST
STAT_AVX_CONST equ 1
.const
align 16
STAT_AVX_Magic   QWORD 4 dup(4530000000000000h)         ;High half: 2^84
STAT_AVX_MagicLo QWORD 4 dup(4330000000000000h)         ;Low half: 2^52
STAT_AVX_Sign    QWORD 4 dup(0000000080000000h)
STAT_AVX_Index   REAL8 0.0, 1.0, 2.0, 3.0
STAT_AVX_Step    REAL8 4 dup(4.0)
STAT_AVX_Step2   REAL8 2 dup(2.0)
STAT_AVX_MagicHi REAL8 4530000080000000r                ;2^84 + 2^63
STAT_AVX_MagicC  REAL8 4530000080100000r                ;2^84 + 2^63 + 2^52
STAT_AVX_One     REAL8 1.0
STAT_AVX_Half    REAL8 0.5
STAT_AVX_MxCsr   DWORD 1FA0h                            ;Default value and precision flag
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
    vstmxcsr DWORD ptr [esp]
    mov eax, [esp]
    or eax, 20h
    cmp eax, 1FA0h
  else
    vstmxcsr DWORD ptr [rsp + 8]                        ;;Shadow space
    mov r10d, [rsp + 8]
    mov r11d, r10d
    or r11d, 20h
    cmp r11d, 1FA0h
  endif
  je Ready
  vldmxcsr STAT_AVX_MxCsr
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
    vstmxcsr DWORD ptr [esp + 4]
    mov edx, [esp]
    mov eax, [esp + 4]
    or edx, 20h
    cmp eax, edx
    je Ready
    vldmxcsr DWORD ptr [esp]
  Ready:
    add esp, 8
  else
    mov [rsp + 8], r10d
    vstmxcsr DWORD ptr [rsp + 16]
    mov eax, [rsp + 16]
    or r10d, 20h
    cmp eax, r10d
    je Ready
    vldmxcsr DWORD ptr [rsp + 8]
  Ready:
  endif
  test eax, 1Fh                                         ;;IE, DE, ZE, OE, UE
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$ToHalves
; Purpose:    Convert SQWORDs to 2 REAL8s: 2^84 + 2^63 + high half*2^32 and 2^52 + low half.
;             The difference to the halves of another value is exact.
; Arguments:  Arg1: Register type: ymm or xmm.
;             Arg2: Register number with the SQWORDs, receives the low halves.
;             Arg3: Register number that receives the high halves.
;             Arg4: Memory operand type.
; Return:     Nothing.

$$ToHalves macro Reg:req, Lo:req, Hi:req, MemType:req
  vpermilps Reg&Hi, Reg&Lo, 0F5h                        ;;Copy the high DWORDs to the low DWORDs
  vblendps Reg&Hi, Reg&Hi, MemType ptr STAT_AVX_Magic, 0AAh
  vxorps Reg&Hi, Reg&Hi, MemType ptr STAT_AVX_Sign
  vblendps Reg&Lo, Reg&Lo, MemType ptr STAT_AVX_MagicLo, 0AAh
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
    vmovsd xmm&Tmp, REAL8 ptr [Address]
    $$ToHalves xmm, Tmp, Dst, xmmword
    vsubsd xmm&Dst, xmm&Dst, STAT_AVX_MagicC
    vaddsd xmm&Dst, xmm&Dst, xmm&Tmp
  elseifidn $$TypeName, <R8>
    vmovsd xmm&Dst, REAL8 ptr [Address]
  elseifidn $$TypeName, <R4>
    vmovss xmm&Dst, REAL4 ptr [Address]
    vcvtps2pd xmm&Dst, xmm&Dst
  else
    vmovd xmm&Dst, DWORD ptr [Address]
    vcvtdq2pd xmm&Dst, xmm&Dst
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
  vminsd xmm3, xmm2, xmm4
  vmaxsd xmm2, xmm2, xmm4
  vminsd xmm2, xmm2, xmm5
  vmaxsd xmm2, xmm2, xmm3                               ;;xmm2 = median
  if SRC_IS_QWORD
    vaddsd xmm4, xmm2, STAT_AVX_MagicHi                 ;;Rounded to a multiple of 2^32
    vsubsd xmm5, xmm4, STAT_AVX_MagicHi
    vsubsd xmm5, xmm2, xmm5                             ;;Rest, exact
    vaddsd xmm5, xmm5, REAL8 ptr STAT_AVX_MagicLo
    vmovddup xmm2, xmm4
    vinsertf128 ymm2, ymm2, xmm2, 1
    vmovddup xmm&KLo, xmm5
    vinsertf128 ymm&KLo, ymm&KLo, xmm&KLo, 1
  else
    vmovddup xmm2, xmm2
    vinsertf128 ymm2, ymm2, xmm2, 1
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Diff
; Purpose:    Load 4 or 2 values and subtract the reference value.
; Arguments:  Arg1: Register type: ymm or xmm.
;             Arg2: Register number that receives the differences.
;             Arg3: Temporary register number (QWORDs only).
;             Arg4: Register number of the low halves (QWORDs only).
;             Arg5: Address.
; Return:     Nothing.

$$Diff macro Reg:req, Dst:req, Tmp:req, KLo:req, Address:req
  ifidn <Reg>, <ymm>
    ifidn $$TypeName, <QW>
      vmovupd ymm&Tmp, ymmword ptr [Address]
      $$ToHalves ymm, Tmp, Dst, ymmword
    elseifidn $$TypeName, <R8>
      vmovupd ymm&Dst, ymmword ptr [Address]
    elseifidn $$TypeName, <R4>
      vcvtps2pd ymm&Dst, xmmword ptr [Address]
    else
      vcvtdq2pd ymm&Dst, xmmword ptr [Address]
    endif
  else
    ifidn $$TypeName, <QW>
      vmovupd xmm&Tmp, xmmword ptr [Address]
      $$ToHalves xmm, Tmp, Dst, xmmword
    elseifidn $$TypeName, <R8>
      vmovupd xmm&Dst, xmmword ptr [Address]
    elseifidn $$TypeName, <R4>
      vcvtps2pd xmm&Dst, QWORD ptr [Address]
    else
      vcvtdq2pd xmm&Dst, QWORD ptr [Address]
    endif
  endif
  vsubpd Reg&Dst, Reg&Dst, Reg&2
  if SRC_IS_QWORD
    vsubpd Reg&Tmp, Reg&Tmp, Reg&KLo
    vaddpd Reg&Dst, Reg&Dst, Reg&Tmp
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
    vmovsd xmm&Tmp, REAL8 ptr [Address]
    $$ToHalves xmm, Tmp, Dst, xmmword
    vsubsd xmm&Dst, xmm&Dst, xmm2
    vsubsd xmm&Tmp, xmm&Tmp, xmm&KLo
    vaddsd xmm&Dst, xmm&Dst, xmm&Tmp
    vmovq xmm&Dst, xmm&Dst                              ;;Clear the upper element
  else
    ifidn $$TypeName, <R8>
      vmovsd xmm&Dst, REAL8 ptr [Address]
    elseifidn $$TypeName, <R4>
      vmovss xmm&Dst, REAL4 ptr [Address]
      vcvtps2pd xmm&Dst, xmm&Dst
    else
      vmovd xmm&Dst, DWORD ptr [Address]
      vcvtdq2pd xmm&Dst, xmm&Dst
    endif
    vsubsd xmm&Dst, xmm&Dst, xmm2
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Reduce4
; Purpose:    Add the upper to the lower 2 elements.
; Arguments:  Arg1: Register number.
;             Arg2: Temporary register number.
; Return:     Nothing.

$$Reduce4 macro Num:req, Tmp:req
  vextractf128 xmm&Tmp, ymm&Num, 1
  vaddpd xmm&Num, xmm&Num, xmm&Tmp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$Reduce2
; Purpose:    Add the upper to the lower element.
; Arguments:  Arg1: Register number.
;             Arg2: Temporary register number.
; Return:     Nothing.

$$Reduce2 macro Num:req, Tmp:req
  vunpckhpd xmm&Tmp, xmm&Num, xmm&Num
  vaddsd xmm&Num, xmm&Num, xmm&Tmp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$LoadN
; Purpose:    Convert the array count to REAL8.
; Arguments:  Arg1: Register number.
;             Arg2: Memory operand, bitness sized.
; Return:     Nothing.

$$LoadN macro Num:req, Count:req
  vxorpd xmm&Num, xmm&Num, xmm&Num
  if TARGET_BITNESS eq 32
    vcvtsi2sd xmm&Num, xmm&Num, DWORD ptr Count
  else
    vcvtsi2sd xmm&Num, xmm&Num, QWORD ptr Count
  endif
endm
