; ==================================================================================================
; Title:      Err2StrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\Err2Str_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <Err2StrA>

; --------------------------------------------------------------------------------------------------
; Procedure:  Err2StrA
; Purpose:    Translate a system error code to an ANSI string.
; Arguments:  Arg1: Error code.
;             Arg2: -> ANSI string buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
; Return:     Nothing.

% include &ObjMemPath&Common\Err2Str_TX.inc

end
