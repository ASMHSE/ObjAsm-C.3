; ==================================================================================================
; Title:      StrToSt0_WX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - A string with a character > 0FFh is not a number and returns f_ERROR. Before, the
;                 rest of the string from this character on was ignored.
;               - Strings of any length are safe. Before, 1024 or more characters were written beyond
;                 the end of the local buffer.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrToSt0W
; Purpose:    Load a WIDE string representation of a floating point number into the st(0)
;             FPU register.
; Arguments:  Arg1: -> WIDE string floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Note:      - Based on the work of Raymond Filiatreault (FpuLib).
;            - Source string should not be greater than 19 chars + zero terminator.
;            - A string with more than 1023 characters behind the leading spaces returns f_ERROR.

.code
align ALIGN_CODE
StrToSt0W proc pSource:POINTER
  local cBuffer[1024]:CHRA

  ?mov ecx, pSource                                     ;xcx -> Source string
@@:
  movzx eax, CHRW ptr [xcx]
  add xcx, sizeof(CHRW)
  cmp eax, " "
  je @B                                                 ;Eliminate leading spaces

  lea xdx, cBuffer
@@Copy:
  cmp eax, 0FFh
  ja @@Error                                            ;Not a number
  mov CHRA ptr [xdx], al
  test eax, eax
  jz @@Convert                                          ;ZTC copied
  inc xdx
  lea xax, cBuffer + sizeof(cBuffer)
  cmp xdx, xax
  je @@Error                                            ;String too long
  movzx eax, CHRW ptr [xcx]
  add xcx, sizeof(CHRW)
  jmp @@Copy

@@Convert:
  invoke StrToSt0A, addr cBuffer
  ret

@@Error:
  mov eax, f_ERROR                                      ;The FPU stack is unchanged
  ret
StrToSt0W endp
