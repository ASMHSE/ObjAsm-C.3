; ==================================================================================================
; Title:      uqqqRem.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, March 2024.
;               - Initial release.
;               - Inspired by Microsoft's ullrem.asm (nt5src-master).
;             Version C.1.1, December 2026
;               - Shift loop replaced by a single shift.
;               - Unnecessary division avoided.
;             Version C.1.2, December 2026
;               - New code in Common\xxxxDiv_XP.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <uqqqRem>
$Signed equ 0
$Result equ 2

; --------------------------------------------------------------------------------------------------
; Procedure:  uqqqRem
; Purpose:    Calculate the remainder of the division of 2 unsigned QWORDs.
;             (64-bit) Dividend divided by (64-bit) Divisor => (64-bit) Remainder.
; Arguments:  Arg1: Dividend unsigned low word.
;             Arg2: Dividend unsigned high word.
;             Arg3: Divisor unsigned low word.
;             Arg4: Divisor unsigned high word.
; Return:     edx::eax = Unsigned remainder.

% include &ObjMemPath&Common\xxxxDiv_XP.inc

end
