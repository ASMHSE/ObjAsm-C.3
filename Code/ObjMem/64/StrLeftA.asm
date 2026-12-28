; ==================================================================================================
; Title:      StrLeftA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrLeft_TX.inc.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc
TARGET_STR_TYPE = STR_TYPE_ANSI
% include &ObjMemPath&ObjMemWin.cop

ProcName textequ <StrLeftA>

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLeftA
; Purpose:    Extract the left n characters of the source ANSI string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of copied characters, not including the ZTC.

% include &ObjMemPath&Common\StrLeft_TX.inc

end
