; ==================================================================================================
; Title:      soooRem.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Inspired by Microsoft's llRem.asm (nt5src-master).
;             Version C.1.1, December 2026
;               - Shift loop replaced by a single shift.
;               - Unnecessary division avoided.
;             Version C.1.2, December 2026
;               - New code in Common\xxxxDiv_XP.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <soooRem>
$Signed equ 1
$Result equ 2

; --------------------------------------------------------------------------------------------------
; Procedure:  soooRem
; Purpose:    Calculate the remainder of the division of 2 signed OWORDs.
;             (128-bit) Dividend divided by (128-bit) Divisor => (128-bit) Remainder.
; Arguments:  Arg1: Dividend signed low word.
;             Arg2: Dividend signed high word.
;             Arg3: Divisor signed low word.
;             Arg4: Divisor signed high word.
; Return:     rdx:rax = Signed remainder.

% include &ObjMemPath&Common\xxxxDiv_XP.inc

end
