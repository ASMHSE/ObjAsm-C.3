; ==================================================================================================
; Title:      ShortToLongPathNameA.asm
; Author:     G. Friedrich / J. Trudgen
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\ShortToLongPathName_AX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

; --------------------------------------------------------------------------------------------------
; Procedure:  ShortToLongPathNameA
; Purpose:    Allocate a new ANSI string containing the long path of a short path string.
; Arguments:  Arg1: -> Short path ANSI string.
; Return:     eax -> Long path ANSI string or NULL if failed.

% include &ObjMemPath&Common\ShortToLongPathName_AX.inc

end
