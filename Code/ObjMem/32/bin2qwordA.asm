; ==================================================================================================
; Title:      bin2qwordA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\bin2reg_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <bin2qwordA>
BIT_COUNT = 64

; --------------------------------------------------------------------------------------------------
; Procedure:  bin2qwordA
; Purpose:    Load an ANSI string binary representation of a QWORD.
; Arguments:  Arg1: -> ANSI binary string.
; Return:     edx::eax = QWORD.

% include &ObjMemPath&Common\bin2reg_TX.inc

end
