; ==================================================================================================
; Title:      StrW2NewStrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2NewStrA
; Purpose:    Create a new StringA with the content of a STRINGW.
; Arguments:  Arg1: -> STRINGW.
; Return:     eax -> STRINGW. When no longer needed, it must be freed using StrDisposeA.

% include &ObjMemPath&Common\StrW2NewStrA_X.inc

end
