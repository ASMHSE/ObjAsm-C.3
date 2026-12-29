; ==================================================================================================
; Title:      StrA2NewStrW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrA2NewStrW_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2NewStrW_SCL
; Purpose:    Create a new StringW with the content of a STRINGA.
; Arguments:  Arg1: -> STRINGA.
; Return:     eax -> STRINGW. When no longer needed, it must be freed using StrDisposeW.

% include &ObjMemPath&Common\StrA2NewStrW_X.inc

end
