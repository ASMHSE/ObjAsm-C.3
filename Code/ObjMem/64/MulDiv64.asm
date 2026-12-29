; ==================================================================================================
; Title:      MulDiv64.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - One multiplication and one or two divisions, without calls.
;             Version C.1.2, December 2026
;               - Faster 32 bit division if the product and the divisor are smaller than 2^32.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  MulDiv64
; Purpose:    Multiply 2 signed QWORDs and divide the product by another signed QWORD
;             with 128-bit precision.
;             (64-bit) Multiplicand multiplied by (64-bit) Multiplier divided by (64-bit) Divisor =
;             (128-bit) Result.
; Arguments:  Arg1: Signed multiplicand.
;             Arg2: Signed multiplier.
;             Arg3: Signed divisor.
; Return:     rdx:rax = Signed result.

OPTION PROC:NONE

.code
align ALIGN_CODE
MulDiv64 proc sqMultiplicand:SQWORD, sqMultiplier:SQWORD, sqDivisor:SQWORD
  mov rax, rcx
  imul rdx                                              ;rdx:rax = signed product
  mov r9, rdx
  sar r9, 63                                            ;r9 = -1 if the product is negative
  xor rax, r9
  xor rdx, r9
  sub rax, r9
  sbb rdx, r9                                           ;rdx:rax = |product|
  mov r10, r8
  sar r10, 63
  xor r8, r10
  sub r8, r10                                           ;r8 = |divisor|
  xor r9, r10                                           ;r9 = -1 if the result is negative
  xor r10d, r10d                                        ;r10 = high word of the quotient
  mov rcx, rax
  or rcx, r8
  shr rcx, 32
  or rcx, rdx
  jz @@Short                                            ;Both numbers are smaller than 2^32
  cmp rdx, r8
  jb @F                                                 ;Also a divisor of 0 goes to the 1st div
  mov rcx, rax
  mov rax, rdx
  xor edx, edx
  div r8
  mov r10, rax
  mov rax, rcx
@@:
  div r8
@@SetSign:
  mov rdx, r10
  xor rax, r9                                           ;Set the sign
  xor rdx, r9
  sub rax, r9
  sbb rdx, r9
  ret

@@Short:
  div r8d                                               ;edx = 0 here
  jmp @@SetSign
MulDiv64 endp

OPTION PROC:DEFAULT

end
