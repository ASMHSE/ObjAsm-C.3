; ==================================================================================================
; Title:      StrEndW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Faster code in Common\StrEnd_SCL_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrEndW_SCL>
$Result textequ <RESULT_END>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndW_SCL
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     eax -> ZTC.

% include &ObjMemPath&Common\StrEnd_SCL_TX.inc

end
