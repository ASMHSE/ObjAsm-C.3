; ==================================================================================================
; Title:      DllErr2StrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\DllErr2Str_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_WIDE
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <DllErr2StrW>

; --------------------------------------------------------------------------------------------------
; Procedure:  DllErr2StrW
; Purpose:    Translate an error code to a WIDE string stored in a DLL.
; Arguments:  Arg1: Error code.
;             Arg2: -> WIDE character buffer.
;             Arg3: Buffer size in characters, inclusive ending terminator.
;             Arg4: -> DLL WIDE name.
; Return:     Nothing.

% include &ObjMemPath&Common\DllErr2Str_TX.inc

end
