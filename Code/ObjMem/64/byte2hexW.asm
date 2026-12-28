; ==================================================================================================
; Title:      byte2hexW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, July 2022
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\byte2hex_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <byte2hexW>

; --------------------------------------------------------------------------------------------------
; Procedure:  byte2hexW
; Purpose:    Convert a BYTE to its hexadecimal WIDE string representation.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: BYTE value.
; Return:     Nothing.
; Notes:      The destination buffer must be at least 6 BYTEs large to allocate the output string
;             (2 character WORDs + ZTC = 6 BYTEs).

% include &ObjMemPath&Common\byte2hex_TX.inc

end
