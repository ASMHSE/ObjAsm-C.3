; ==================================================================================================
; Title:      ShortToLongPathNameW.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <ShortToLongPathNameW>

; --------------------------------------------------------------------------------------------------
; Procedure:  ShortToLongPathNameW
; Purpose:    Allocate a new WIDE string containing the long path of a short path string.
; Arguments:  Arg1: -> Short path WIDE string.
; Return:     eax -> Long path WIDE string or NULL if failed.

% include &ObjMemPath&Common\ShortToLongPathName_TX.inc

end
