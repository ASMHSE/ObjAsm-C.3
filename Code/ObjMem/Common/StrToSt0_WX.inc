; ==================================================================================================
; Title:      StrToSt0_WX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrToSt0W
; Purpose:    Load a WIDE string representation of a floating point number into the st(0)
;             FPU register.
; Arguments:  Arg1: -> WIDE string floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Note:      - Based on the work of Raymond Filiatreault (FpuLib).
;            - Source string should not be greater than 19 chars + zero terminator.

.code
align ALIGN_CODE
StrToSt0W proc pSource:POINTER
  local cBuffer[1024]:CHRA

  invoke StrW2StrA, addr cBuffer, pSource
  invoke StrToSt0A, addr cBuffer
  ret
StrToSt0W endp
