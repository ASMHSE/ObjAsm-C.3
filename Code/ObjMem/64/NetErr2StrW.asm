; ==================================================================================================
; Title:      NetErr2StrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\NetErr2Str_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <NetErr2StrW>

; --------------------------------------------------------------------------------------------------
; Procedure:  NetErr2StrW
; Purpose:    Translate a network error code to a WIDE string.
; Arguments:  Arg1: Error code.
;             Arg2: -> WIDE string buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
; Return:     eax = Number CHRW stored in the output buffer, excluding the ZTC.

% include &ObjMemPath&Common\NetErr2Str_TX.inc

end
