; ==================================================================================================
; Title:      StrRepChrA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrRepChrA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRepChrA_SCL
; Purpose:    Create a new string filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     eax -> New string or NULL if failed.

% include &ObjMemPath&Common\StrRepChr_TX.inc

end
