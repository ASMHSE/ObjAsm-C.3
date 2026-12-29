; ==================================================================================================
; Title:      sqqqDiv.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - Faster 32 bit division if both numbers are smaller than 2^32.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  sqqqDiv
; Purpose:    Divide 2 signed QWORDs.
;             (64-bit) Dividend divided by (64-bit) Divisor = (64-bit) Quotient.
; Arguments:  Arg1: Dividend signed low word.
;             Arg2: Dividend signed high word.
;             Arg3: Divisor signed low word.
;             Arg4: Divisor signed high word.
; Return:     rax = edx::eax = Signed quotient.

OPTION PROC:NONE

.code
align ALIGN_CODE
sqqqDiv proc sdDividendLo:SDWORD, sdDividendHi:SDWORD, \
             sdDivisorLo:SDWORD, sdDivisorHi:SDWORD
  ;ecx = sdDividendLo, edx = sdDividendHi, r8d = sdDivisorLo, r9d = sdDivisorHi
  mov eax, ecx                                          ;Zero-extend the low DWORD
  shl rdx, 32
  or rax, rdx                                           ;rax = dividend
  mov ecx, r8d
  shl r9, 32
  or rcx, r9                                            ;rcx = divisor
  mov rdx, rax
  or rdx, rcx
  shr rdx, 32
  jz @F                                                 ;Both numbers are smaller than 2^32
  cqo                                                   ;Sign extend into rdx
  idiv rcx
  mov rdx, rax
  shr rdx, 32
  ret
@@:
  div ecx                                               ;edx = 0 here
  xor edx, edx
  ret
sqqqDiv endp

OPTION PROC:DEFAULT

end

