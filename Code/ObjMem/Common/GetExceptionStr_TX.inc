; ==================================================================================================
; Title:      GetExceptionStr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GetExceptionStrA / GetExceptionStrW
; Purpose:    Translate an exception code to a string.
; Arguments:  Arg1: Exception code.
; Return:     xax -> string.

if TARGET_BITNESS eq 32
  @ArgSize equ 4                                        ;Stack space of the arguments
else
  @ArgSize equ 0
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc dExceptionCode:DWORD
  ?mov ecx, [esp + 4]                                   ;dExceptionCode
  cmp ecx, 0C0000005h                                   ;EXCEPTION_ACCESS_VIOLATION
  jne @F
  mov xax, $OfsCStr("EXCEPTION_ACCESS_VIOLATION")
  ret @ArgSize
@@:
  cmp ecx, 0C000008Ch                                   ;EXCEPTION_ARRAY_BOUNDS_EXCEEDED
  jne @F
  mov xax, $OfsCStr("EXCEPTION_ARRAY_BOUNDS_EXCEEDED")
  ret @ArgSize
@@:
  cmp ecx, 080000003h                                   ;EXCEPTION_BREAKPOINT
  jne @F
  mov xax, $OfsCStr("EXCEPTION_BREAKPOINT")
  ret @ArgSize
@@:
  cmp ecx, 080000002h                                   ;EXCEPTION_DATATYPE_MISALIGNMENT
  jne @F
  mov xax, $OfsCStr("EXCEPTION_DATATYPE_MISALIGNMENT")
  ret @ArgSize
@@:
  cmp ecx, 0C000008Dh                                   ;EXCEPTION_FLT_DENORMAL_OPERAND
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_DENORMAL_OPERAND")
  ret @ArgSize
@@:
  cmp ecx, 0C000008Eh                                   ;EXCEPTION_FLT_DIVIDE_BY_ZERO
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_DIVIDE_BY_ZERO")
  ret @ArgSize
@@:
  cmp ecx, 0C000008Fh                                   ;EXCEPTION_FLT_INEXACT_RESULT
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_INEXACT_RESULT")
  ret @ArgSize
@@:
  cmp ecx, 0C0000090h                                   ;EXCEPTION_FLT_INVALID_OPERATION
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_INVALID_OPERATION")
  ret @ArgSize
@@:
  cmp ecx, 0C0000091h                                   ;EXCEPTION_FLT_OVERFLOW
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_OVERFLOW")
  ret @ArgSize
@@:
  cmp ecx, 0C0000092h                                   ;EXCEPTION_FLT_STACK_CHECK
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_STACK_CHECK")
  ret @ArgSize
@@:
  cmp ecx, 0C0000093h                                   ;EXCEPTION_FLT_UNDERFLOW
  jne @F
  mov xax, $OfsCStr("EXCEPTION_FLT_UNDERFLOW")
  ret @ArgSize
@@:
  cmp ecx, 0C000001Dh                                   ;EXCEPTION_ILLEGAL_INSTRUCTION
  jne @F
  mov xax, $OfsCStr("EXCEPTION_ILLEGAL_INSTRUCTION")
  ret @ArgSize
@@:
  cmp ecx, 0C0000006h                                   ;EXCEPTION_IN_PAGE_ERROR
  jne @F
  mov xax, $OfsCStr("EXCEPTION_IN_PAGE_ERROR")
  ret @ArgSize
@@:
  cmp ecx, 0C0000094h                                   ;EXCEPTION_INT_DIVIDE_BY_ZERO
  jne @F
  mov xax, $OfsCStr("EXCEPTION_INT_DIVIDE_BY_ZERO")
  ret @ArgSize
@@:
  cmp ecx, 0C0000095h                                   ;EXCEPTION_INT_OVERFLOW
  jne @F
  mov xax, $OfsCStr("EXCEPTION_INT_OVERFLOW")
  ret @ArgSize
@@:
  cmp ecx, 080000004h                                   ;EXCEPTION_SINGLE_STEP
  jne @F
  mov xax, $OfsCStr("EXCEPTION_SINGLE_STEP")
  ret @ArgSize
@@:
  mov xax, $OfsCStr("UNKNOWN_EXCEPTION")
  ret @ArgSize
ProcName endp

OPTION PROC:DEFAULT
