; ==================================================================================================
; Title:      MulDiv64.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  MulDiv64
; Purpose:    Multiply 2 signed QWORDs and divide the product by another signed QWORD
;             with 128-bit precision.
; Arguments:  Arg1: Signed multiplicand.
;             Arg2: Signed multiplier.
;             Arg3: Signed divisor.
; Return:     edx::eax = Signed result.
; Note:       The result must fit in a signed QWORD, otherwise a division exception is raised, like
;             the idiv instruction does. The 64-bit version returns 128 bits.

.code
align ALIGN_CODE
MulDiv64 proc uses ebx sqMultiplicand:SQWORD, sqMultiplier:SQWORD, sqDivisor:SQWORD
  invoke soqqMul, SDWORD ptr sqMultiplicand[0], SDWORD ptr sqMultiplicand[4], \
                  SDWORD ptr sqMultiplier[0], SDWORD ptr sqMultiplier[4]
  invoke sqoqDivRem, eax, edx, ecx, ebx, SDWORD ptr sqDivisor[0], SDWORD ptr sqDivisor[4]
  ret
MulDiv64 endp

end
