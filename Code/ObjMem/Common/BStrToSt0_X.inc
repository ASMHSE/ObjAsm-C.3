; ==================================================================================================
; Title:      BStrToSt0_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrToSt0
; Purpose:    Load a BSTR representation of a floating point number into the st(0) FPU register.
; Arguments:  Arg1: -> BSTR floating point number.
; Return:     eax = Result code f_OK or f_ERROR.
; Note:       - NULL, an empty BSTR or a BSTR with embedded zeros is not a number.
;             - For the format of the number see StrToSt0W.

.code
align ALIGN_CODE
BStrToSt0 proc pBStr:POINTER
  ?mov ecx, pBStr                                       ;xcx -> BSTR
  test xcx, xcx
  jz @@Error                                            ;NULL = empty BSTR

  mov eax, DWORD ptr [xcx - sizeof(DWORD)]
  shr eax, 1                                            ;eax = length in characters
  mov xdx, xcx
@@:
  test eax, eax
  jz @@Convert                                          ;No embedded zero found
  cmp CHRW ptr [xdx], 0
  je @@Error                                            ;StrToSt0W would ignore the rest
  add xdx, sizeof(CHRW)
  dec eax
  jmp @B

@@Convert:
  invoke StrToSt0W, xcx
  ret

@@Error:
  mov eax, f_ERROR                                      ;The FPU stack is unchanged
  ret
BStrToSt0 endp
