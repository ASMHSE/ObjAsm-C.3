; ==================================================================================================
; Title:      StrCountA_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrCountA_SCL>
SIMD_SUFFIX textequ <_SCL>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCountA_SCL
; Purpose:    Count the occurrences of a string in another string with case sensitivity.
;             Occurrences that overlap a previous one are not counted.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     eax = Number of occurrences. 0 if the searched string is empty.

% include &ObjMemPath&Common\StrCount_TX.inc

end
