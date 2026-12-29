; ==================================================================================================
; Title:      sqqqDivRem.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Inspired by Microsoft's lldvrm.asm (nt5src-master).
;             Version C.1.1, December 2026
;               - Shift loop replaced by a single shift.
;               - Unnecessary division avoided.
;             Version C.1.2, December 2026
;               - New code in Common\xxxxDiv_XP.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <sqqqDivRem>
$Signed equ 1
$Result equ 3

; --------------------------------------------------------------------------------------------------
; Procedure:  sqqqDivRem
; Purpose:    Divide 2 signed QWORDs.
;             (64-bit) Dividend divided by (64-bit) Divisor = (64-bit) Quotient.
; Arguments:  Arg1: Dividend signed low word.
;             Arg2: Dividend signed high word.
;             Arg3: Divisor signed low word.
;             Arg4: Divisor signed high word.
; Return:     edx::eax = Signend quotient.
;             ebx::ecx = Signend remainder.
; Note:       Don't include ebx in the uses clause.

% include &ObjMemPath&Common\xxxxDiv_XP.inc

end
