; ==================================================================================================
; Title:      uoooDivRem.asm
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


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <uoooDivRem>
$Signed equ 0
$Result equ 3

; --------------------------------------------------------------------------------------------------
; Procedure:  uoooDivRem
; Purpose:    Divide 2 unsigned OWORDs.
;             (128-bit) Dividend divided by (128-bit) Divisor = (128-bit) Quotient.
; Arguments:  Arg1: Dividend unsigned low word.
;             Arg2: Dividend unsigned high word.
;             Arg3: Divisor unsigned low word.
;             Arg4: Divisor unsigned high word.
; Return:     rdx:rax = Unsigned quotient.
;             rbx:rcx = Unsigned remainder.
; Note:       Don't include rbx in the uses clause.

% include &ObjMemPath&Common\xxxxDiv_XP.inc

end
