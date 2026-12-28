; ==================================================================================================
; Title:      BStr2NewStrA.asm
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
; Procedure:  BStr2NewStrA
; Purpose:    Create a new STRINGA with the content of a BSTR.
; Arguments:  Arg1: BSTR.
; Return:     eax -> STRINGA. When no longer needed, it must be freed using StrDisposeA.

% include &ObjMemPath&Common\BStr2NewStrA_X.inc

end
