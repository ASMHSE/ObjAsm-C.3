; ==================================================================================================
; Title:      byte2hexA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, July 2022
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\byte2hex_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <byte2hexA>

; --------------------------------------------------------------------------------------------------
; Procedure:  byte2hexA
; Purpose:    Convert a BYTE to its hexadecimal ANSI string representation.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: BYTE value.
; Return:     Nothing.
; Notes:      The destination buffer must be at least 3 BYTEs large to allocate the output string
;             (2 character BYTEs + ZTC = 3 BYTEs).

% include &ObjMemPath&Common\byte2hex_TX.inc

end
