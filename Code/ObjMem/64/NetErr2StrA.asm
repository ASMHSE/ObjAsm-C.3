; ==================================================================================================
; Title:      NetErr2StrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\NetErr2Str_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <NetErr2StrA>

; --------------------------------------------------------------------------------------------------
; Procedure:  NetErr2StrA
; Purpose:    Translate a network error code to an ANSI string.
; Arguments:  Arg1: Error code.
;             Arg2: -> ANSI character buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
; Return:     eax = Number CHRA stored in the output buffer, excluding the ZTC.

% include &ObjMemPath&Common\NetErr2Str_TX.inc

end
