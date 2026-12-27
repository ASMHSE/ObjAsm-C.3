; ==================================================================================================
; Title:      StrPosW_SCL.asm
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrPosW_SCL>
POS_LIMITED = FALSE

; --------------------------------------------------------------------------------------------------
; Procedure:  StrPosW_SCL
; Purpose:    Find the first occurrence of string 2 in string 1.
; Arguments:  Arg1: -> WIDE string to look in.
;             Arg2: -> WIDE string to search for.
; Return:     eax -> Occurrence or NULL if not found or if string 2 is empty.

% include &ObjMemPath&Common\StrPos_SCL_TX.inc

end
