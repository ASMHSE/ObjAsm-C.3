; ==================================================================================================
; Title:      StrLengthW_SCL.asm
; Author:     G. Friedrich
; Version:    C.2.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.2.0, May 2026
;               - ~50% faster than C.1.0 on typical workloads.
;             Version C.2.1, December 2026
;               - Code moved to Common\StrLength_TX.inc.
;             Version C.2.2, December 2026
;               - New code in Common\StrEnd_SCL_TX.inc, no call of StrSize.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrLengthW_SCL>
$Result textequ <RESULT_LENGTH>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthW_SCL (scalar)
; Purpose:    Determine the length of a WIDE string not including the zero terminating character.
; Arguments:  Arg1: -> WIDE string.
; Return:     eax = Length of the string in characters.

% include &ObjMemPath&Common\StrEnd_SCL_TX.inc

end
