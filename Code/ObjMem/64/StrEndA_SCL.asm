; ==================================================================================================
; Title:      StrEndA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Faster code in Common\StrEnd_SCL_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrEndA_SCL>
$Result textequ <RESULT_END>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndA_SCL
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     rax -> ZTC.

% include &ObjMemPath&Common\StrEnd_SCL_TX.inc

end
