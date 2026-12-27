; ==================================================================================================
; Title:      Stat_SCL_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
;               - Macros and constants of the statistics procedures CalcVariancexx_SCL and
;                 SLR_Calc_xx_SCL. Before including this file, define SRC_TYPE.
; ==================================================================================================


ifndef STAT_SCL_CONST
STAT_SCL_CONST equ 1
.const
align 4
STAT_SCL_Half  REAL4 0.5
STAT_SCL_2P64  REAL4 5F800000r                          ;2^64
endif

ifidn @SubStr(%SRC_TYPE, 1), <DWORD>
  SRC_KIND = 4
elseifidn @SubStr(%SRC_TYPE, 1), <QWORD>
  SRC_KIND = 8
else
  SRC_KIND = 0                                          ;Floating point
endif

; --------------------------------------------------------------------------------------------------
; Macro:      $$FldInt128
; Purpose:    Load a signed 128 bit integer onto the FPU stack (64 bit only).
; Arguments:  Arg1: Register with the low half.
;             Arg2: Register with the high half.
;             Arg3: Offset from rsp of a free QWORD.
;             Arg4: Offset from rsp of another free QWORD.
; Return:     st(0) = value. Both registers are destroyed.
; Notes:      The low half is loaded as signed value and the high half is corrected accordingly.
;             So small negative values are loaded without rounding errors.

$$FldInt128 macro RegLo, RegHi, Ofs1, Ofs2
  mov [rsp + Ofs1], RegLo
  shr RegLo, 63
  add RegHi, RegLo
  mov [rsp + Ofs2], RegHi
  fild QWORD ptr [rsp + Ofs2]
  fmul STAT_SCL_2P64
  fild QWORD ptr [rsp + Ofs1]
  faddp st(1), st(0)
endm
