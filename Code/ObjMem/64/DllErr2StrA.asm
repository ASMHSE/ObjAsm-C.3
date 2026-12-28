; ==================================================================================================
; Title:      DllErr2StrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\DllErr2Str_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <DllErr2StrA>

; --------------------------------------------------------------------------------------------------
; Procedure:  DllErr2StrA
; Purpose:    Translate an error code to an ANSI string stored in a DLL.
; Arguments:  Arg1: Error code.
;             Arg2: -> preallocated ANSI character buffer.
;             Arg3: Buffer size in characters, inclusive ZTC.
;             Arg4: -> DLL ANSI name.
; Return:     Nothing.

% include &ObjMemPath&Common\DllErr2Str_TX.inc

end
