; ==================================================================================================
; Title:      StrRevA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrRevA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRevA_SCL
; Purpose:    Reverse the characters of a string in place.
;             WIDE: surrogate pairs are not kept together.
; Arguments:  Arg1: -> String.
; Return:     rax -> String.

% include &ObjMemPath&Common\StrRev_SCL_TX.inc

end
