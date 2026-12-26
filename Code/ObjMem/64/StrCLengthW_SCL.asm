; ==================================================================================================
; Title:      StrCLengthW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCLengthW_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCLengthW_SCL
; Purpose:    Get the character count of a string with length limitation. Characters beyond
;             dMaxChars are not evaluated, so the string may have no ZTC there.
; Arguments:  Arg1: -> String.
;             Arg2: Maximal character count. -1 = no limitation.
; Return:     eax = Limited character count, excluding the ZTC.

% include &ObjMemPath&Common\StrCLength_SCL_TX.inc

end
