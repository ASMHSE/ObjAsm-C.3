; ==================================================================================================
; Title:      StrLengthA_SCL.asm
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


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrLengthA_SCL>
$Result textequ <RESULT_LENGTH>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthA_SCL (scalar)
; Purpose:    Determine the length of an ANSI string not including the zero terminating character.
; Arguments:  Arg1: -> Source ANSI string.
; Return:     eax = Length of the string in characters.

% include &ObjMemPath&Common\StrEnd_SCL_TX.inc

end
