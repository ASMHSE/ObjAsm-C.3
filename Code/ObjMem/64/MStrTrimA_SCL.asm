; ==================================================================================================
; Title:      MStrTrimA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <MStrTrimA_SCL>
SIMD_SUFFIX textequ <_SCL>
% include &ObjMemPath&Common\MStr_Def.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrTrimA_SCL
; Purpose:    Get the left & right trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New left & right trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

% include &ObjMemPath&Common\MStrTrim_TX.inc

end
